/*
 *  Copyright (C) 2007-2021 Team Kodi (https://kodi.tv)
 *
 *  SPDX-License-Identifier: GPL-2.0-or-later
 *  See LICENSE.md for more information.
 */

/*
xmms-projectM v0.99 - xmms-projectm.sourceforge.net
--------------------------------------------------

Lead Developers:  Carmelo Piccione (cep@andrew.cmu.edu) &
                  Peter Sperl (peter@sperl.com)

We have also been advised by some professors at CMU, namely Roger B. Dannenberg.
http://www-2.cs.cmu.edu/~rbd/

The inspiration for this program was Milkdrop by Ryan Geiss. Obviously.

This code is distributed under the GPL.


THANKS FOR THE CODE!!!
-------------------------------------------------
The base for this program was andy@nobugs.org's XMMS plugin tutorial
http://www.xmms.org/docs/vis-plugin.html

We used some FFT code by Takuya OOURA instead of XMMS' built-in fft code
fftsg.c - http://momonga.t.u-tokyo.ac.jp/~ooura/fft.html

For font rendering we used GLF by Roman Podobedov
glf.c - http://astronomy.swin.edu.au/~pbourke/opengl/glf/

and some beat detection code was inspired by Frederic Patin @
www.gamedev.net/reference/programming/features/beatdetection/
--

"ported" to XBMC by d4rk
d4rk@xbmc.org

*/

#include "Main.h"

//-- Create -------------------------------------------------------------------
// Called once when the visualisation is created by Kodi. Do any setup here.
//-----------------------------------------------------------------------------
namespace
{
/*!
 * Maps the "beat_sens" setting to libprojectM 3.x's beatSensitivity.
 *
 * libprojectM 3.1.12 expects ~1.0 (its default; its own keyboard control clamps to 0..5). It multiplies
 * bass/mid/treb/vol by this factor AND, every frame, the persistent *_att smoothing state as well, so
 * the result is extremely steep: 1.0 -> mean bass_att ~0.65, 1.2 -> ~1.1, 1.5 -> ~3.9 and anything
 * >= ~1.7 pins bass_att/mid_att/treb_att at the clamp value of 100 permanently (even through silence).
 * The old mapping (setting * 2, i.e. 40 by default) therefore ran every audio-reactive preset saturated.
 * The setting value is treated as "twentieths", so the default of 20 gives the library default of 1.0,
 * and the useful range is capped below the point where the response explodes.
 */
float MapBeatSensitivity(int settingValue)
{
  const float value = static_cast<float>(settingValue) / 20.0f;
  return value < 0.0f ? 0.0f : (value > 1.25f ? 1.25f : value);
}
} // namespace

CVisualizationProjectM::CVisualizationProjectM()
  : m_projectM(nullptr),
    m_UserPackFolder(false)
{
  m_configPM.meshX = gx;
  m_configPM.meshY = gy;
  m_targetFps = kodi::addon::GetSettingInt("max_fps");
  if (m_targetFps < minFps || m_targetFps > maxFps)
    m_targetFps = defaultFps;
  // This value is also exposed to presets as the read-only "fps" variable, so keep it truthful.
  m_configPM.fps = m_targetFps;
  m_pacer.SetTargetFps(m_targetFps);
  m_configPM.windowWidth = Width();
  m_configPM.windowHeight = Height();
  m_configPM.aspectCorrection = true;
  m_configPM.easterEgg = 0.0;
  m_configPM.titleFontURL = kodi::addon::GetAddonPath("resources/projectM/fonts/Vera.ttf");
  m_configPM.menuFontURL = kodi::addon::GetAddonPath("resources/projectM/fonts/VeraMono.ttf");
  m_configPM.datadir = kodi::addon::GetAddonPath("resources/projectM");
  m_lastPresetIdx = kodi::addon::GetSettingInt("last_preset_idx");
#ifdef DEBUG
  m_lastLoggedPresetIdx = m_lastPresetIdx;
#endif

  m_configPM.textureSize = kodi::addon::GetSettingInt("quality");
  m_configPM.shuffleEnabled = kodi::addon::GetSettingBoolean("shuffle");

  m_lastLockStatus = kodi::addon::GetSettingBoolean("last_locked_status");
  m_lastPresetDir = kodi::addon::GetSettingString("last_preset_folder");
  m_configPM.smoothPresetDuration = kodi::addon::GetSettingInt("smooth_duration");
  m_configPM.presetDuration = kodi::addon::GetSettingInt("preset_duration");

  ChoosePresetPack(kodi::addon::GetSettingInt("preset_pack"));
  ChooseUserPresetFolder(kodi::addon::GetSettingString("user_preset_folder"));
  m_configPM.beatSensitivity = MapBeatSensitivity(kodi::addon::GetSettingInt("beat_sens"));

#ifndef _WIN32
  InitProjectM();
#endif
}

CVisualizationProjectM::~CVisualizationProjectM()
{
  unsigned int lastindex = 0;
  m_projectM->selectedPresetIndex(lastindex);
  m_shutdown = true;
  kodi::addon::SetSettingInt("last_preset_idx", lastindex);
  kodi::addon::SetSettingString("last_preset_folder", m_projectM->settings().presetURL);
  kodi::addon::SetSettingBoolean("last_locked_status", m_projectM->isPresetLocked());

  if (m_projectM)
  {
    delete m_projectM;
    m_projectM = nullptr;
  }
}

bool CVisualizationProjectM::Start(int channels, int samplesPerSec, int bitsPerSample, const std::string& songName)
{
  m_pacer.Reset();
#ifdef _WIN32
  InitProjectM();

  if (!m_presetsSet)
  {
    std::vector<std::string> presets;
    GetPresets(presets);
    CInstanceVisualization::TransferPresets(presets);
    m_presetsSet = true;
  }
#endif
  return true;
}

//-- Audiodata ----------------------------------------------------------------
// Called by Kodi to pass new audio data to the vis
//-----------------------------------------------------------------------------
void CVisualizationProjectM::AudioData(const float* pAudioData, size_t iAudioDataLength)
{
  std::unique_lock<std::mutex> lock(m_pmMutex);
  if (m_projectM)
    m_projectM->pcm()->addPCMfloat_2ch(pAudioData, iAudioDataLength);
}

//-- Render -------------------------------------------------------------------
// Called once per frame. Do all rendering here.
//-----------------------------------------------------------------------------
void CVisualizationProjectM::Render()
{
  bool rendered = false;
  {
    std::unique_lock<std::mutex> lock(m_pmMutex);
    if (m_projectM)
    {
      m_projectM->renderFrame();
      rendered = true;
#ifdef DEBUG
      unsigned preset;
      m_projectM->selectedPresetIndex(preset);
      if (m_lastLoggedPresetIdx != preset)
        CLog::Log(ADDON_LOG_DEBUG,"PROJECTM - Changed preset to: %s",g_presets[preset]);
      m_lastLoggedPresetIdx = preset;
#endif
    }
  }

  // Kodi calls us once per (vsync locked) GUI frame, i.e. at the display refresh
  // rate. Presets advance once per rendered frame, so cap the rate here.
  // Must be done WITHOUT m_pmMutex held: AudioData() is called from Kodi's
  // audio engine thread and must never wait for a sleeping render thread.
  if (rendered)
    m_pacer.EndFrame();
}

bool CVisualizationProjectM::LoadPreset(int select)
{
  std::unique_lock<std::mutex> lock(m_pmMutex);
  m_projectM->selectPreset(select);
  return true;
}

bool CVisualizationProjectM::PrevPreset()
{
  std::unique_lock<std::mutex> lock(m_pmMutex);
//  switchPreset(ALPHA_PREVIOUS, SOFT_CUT);
  if (!m_projectM->isShuffleEnabled())
    m_projectM->key_handler(PROJECTM_KEYDOWN, PROJECTM_K_p, PROJECTM_KMOD_CAPS); //ignore PROJECTM_KMOD_CAPS
  else
    m_projectM->key_handler(PROJECTM_KEYDOWN, PROJECTM_K_r, PROJECTM_KMOD_CAPS); //ignore PROJECTM_KMOD_CAPS

  return true;
}

bool CVisualizationProjectM::NextPreset()
{
  std::unique_lock<std::mutex> lock(m_pmMutex);
//  switchPreset(ALPHA_NEXT, SOFT_CUT);
  if (!m_projectM->isShuffleEnabled())
    m_projectM->key_handler(PROJECTM_KEYDOWN, PROJECTM_K_n, PROJECTM_KMOD_CAPS); //ignore PROJECTM_KMOD_CAPS
  else
    m_projectM->key_handler(PROJECTM_KEYDOWN, PROJECTM_K_r, PROJECTM_KMOD_CAPS); //ignore PROJECTM_KMOD_CAPS
  return true;
}

bool CVisualizationProjectM::RandomPreset()
{
  std::unique_lock<std::mutex> lock(m_pmMutex);
  m_projectM->setShuffleEnabled(m_configPM.shuffleEnabled);
  return true; 
}

bool CVisualizationProjectM::LockPreset(bool lockUnlock)
{
  std::unique_lock<std::mutex> lock(m_pmMutex);
  m_projectM->setPresetLock(lockUnlock);
  unsigned preset;
  m_projectM->selectedPresetIndex(preset);
  m_projectM->selectPreset(preset);
  return true; 
}

//-- GetPresets ---------------------------------------------------------------
// Return a list of presets to Kodi for display
//-----------------------------------------------------------------------------
bool CVisualizationProjectM::GetPresets(std::vector<std::string>& presets)
{
  std::unique_lock<std::mutex> lock(m_pmMutex);
  int numPresets = m_projectM ? m_projectM->getPlaylistSize() : 0;
  if (numPresets > 0)
  {
    for (unsigned i = 0; i < numPresets; i++)
      presets.push_back(m_projectM->getPresetName(i));
  }
  return (numPresets > 0) ? true : false;
}

//-- GetPreset ----------------------------------------------------------------
// Return the index of the current playing preset
//-----------------------------------------------------------------------------
int CVisualizationProjectM::GetActivePreset()
{
  unsigned preset;
  std::unique_lock<std::mutex> lock(m_pmMutex);
  if(m_projectM && m_projectM->selectedPresetIndex(preset))
    return preset;

  return 0;
}

//-- IsLocked -----------------------------------------------------------------
// Returns true if this add-on use settings
//-----------------------------------------------------------------------------
bool CVisualizationProjectM::IsLocked()
{
  std::unique_lock<std::mutex> lock(m_pmMutex);
  if(m_projectM)
    return m_projectM->isPresetLocked();
  else
    return false;
}

//-- UpdateSetting ------------------------------------------------------------
// Handle setting change request from Kodi
//-----------------------------------------------------------------------------
ADDON_STATUS CVisualizationProjectM::SetSetting(const std::string& settingName, const kodi::addon::CSettingValue& settingValue)
{
  if (settingName.empty() || settingValue.empty())
    return ADDON_STATUS_UNKNOWN;

  {
    std::unique_lock<std::mutex> lock(m_pmMutex);

    // It is now time to set the settings got from xmbc
    if (settingName == "quality")
      m_configPM.textureSize = settingValue.GetInt();
    else if (settingName == "shuffle")
      m_configPM.shuffleEnabled = settingValue.GetBoolean();
    else if (settingName == "last_preset_idx")
      m_lastPresetIdx = settingValue.GetInt();
    else if (settingName == "last_locked_status")
      m_lastLockStatus = settingValue.GetBoolean();
    else if (settingName == "last_preset_folder")
      m_lastPresetDir = settingValue.GetString();
    else if (settingName == "smooth_duration")
      m_configPM.smoothPresetDuration = settingValue.GetInt();
    else if (settingName == "preset_duration")
      m_configPM.presetDuration = settingValue.GetInt();
    else if (settingName == "preset_pack")
      ChoosePresetPack(settingValue.GetInt());
    else if (settingName == "user_preset_folder")
      ChooseUserPresetFolder(settingValue.GetString());
    else if (settingName == "max_fps")
    {
      int value = settingValue.GetInt();
      if (value < minFps || value > maxFps)
        value = defaultFps;
      m_targetFps = value;
      m_configPM.fps = value; // picked up by the next InitProjectM() (see beat_sens below)
      m_pacer.SetTargetFps(value); // pacing itself changes immediately
    }
    else if (settingName == "beat_sens")
      m_configPM.beatSensitivity = MapBeatSensitivity(settingValue.GetInt());
  }
  if (settingName == "beat_sens" && !m_shutdown) // becomes changed in future by a additional value on function
  {
    if (!InitProjectM())    //The last setting value is already set so we (re)initalize
      return ADDON_STATUS_UNKNOWN;
  }
  return ADDON_STATUS_OK;
}

bool CVisualizationProjectM::InitProjectM()
{
  std::unique_lock<std::mutex> lock(m_pmMutex);
  delete m_projectM; //We are re-initializing the engine
  try
  {
    m_projectM = new projectM(m_configPM);
    if (m_configPM.presetURL == m_lastPresetDir)  //If it is not the first run AND if this is the same preset pack as last time
    {
      m_projectM->setPresetLock(m_lastLockStatus);
      m_projectM->selectPreset(m_lastPresetIdx);
    }
    else
    {
      //If it is the first run or a newly chosen preset pack we choose a random preset as first
      if (m_projectM->getPlaylistSize())
        m_projectM->selectPreset((rand() % (m_projectM->getPlaylistSize())));
    }
    return true;
  }
  catch (...)
  {
    kodi::Log(ADDON_LOG_FATAL, "exception in projectM ctor");
    return false;
  }
}

void CVisualizationProjectM::ChoosePresetPack(int pvalue)
{
  switch (pvalue)
  {
    case -1:
      m_UserPackFolder = true;
      break;

    case 0:
      m_UserPackFolder = false;
      m_configPM.presetURL = kodi::addon::GetAddonPath("resources/projectM/presets/presets_bltc201");
      break;

    case 1:
      m_UserPackFolder = false;
      m_configPM.presetURL = kodi::addon::GetAddonPath("resources/projectM/presets/presets_milkdrop");
      break;

    case 2:
      m_UserPackFolder = false;
      m_configPM.presetURL = kodi::addon::GetAddonPath("resources/projectM/presets/presets_milkdrop_104");
      break;

    case 3:
      m_UserPackFolder = false;
      m_configPM.presetURL = kodi::addon::GetAddonPath("resources/projectM/presets/presets_milkdrop_200");
      break;

    case 4:
      m_UserPackFolder = false;
      m_configPM.presetURL = kodi::addon::GetAddonPath("resources/projectM/presets/presets_mischa_collection");
      break;

    case 5:
      m_UserPackFolder = false;
      m_configPM.presetURL = kodi::addon::GetAddonPath("resources/projectM/presets/presets_projectM");
      break;

    case 6:
      m_UserPackFolder = false;
      m_configPM.presetURL = kodi::addon::GetAddonPath("resources/projectM/presets/presets_stock");
      break;

    case 7:
      m_UserPackFolder = false;
      m_configPM.presetURL = kodi::addon::GetAddonPath("resources/projectM/presets/presets_tryptonaut");
      break;

    case 8:
      m_UserPackFolder = false;
      m_configPM.presetURL = kodi::addon::GetAddonPath("resources/projectM/presets/presets_yin");
      break;

    case 9:
      m_UserPackFolder = false;
      m_configPM.presetURL = kodi::addon::GetAddonPath("resources/projectM/presets/tests");
      break;

    case 10:
      m_UserPackFolder = false;
      m_configPM.presetURL = kodi::addon::GetAddonPath("resources/projectM/presets/presets_eyetune");
      break;

    default:
      kodi::Log(ADDON_LOG_FATAL, "CVisualizationProjectM::%s: Should never called with unknown preset pack (%i)", __func__, pvalue);
      break;
  }
}

void CVisualizationProjectM::ChooseUserPresetFolder(std::string pvalue)
{
  if (m_UserPackFolder && !pvalue.empty())
  {
    if (pvalue.back() == '/')
      pvalue.erase(pvalue.length()-1,1);  //Remove "/" from the end
    m_configPM.presetURL = pvalue;
  }
}

ADDONCREATOR(CVisualizationProjectM)
