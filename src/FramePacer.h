/*
 *  SPDX-License-Identifier: GPL-2.0-or-later
 *  See LICENSE.md for more information.
 */

#pragma once

#include <atomic>
#include <chrono>
#include <cstdint>
#include <thread>

/*!
 * \brief Caps how often the visualisation advances, independent of how often
 *        the host (Kodi) calls Render().
 *
 * Kodi calls Render() once per GUI frame and the GUI is vsync locked, so
 * Render() runs at the display refresh rate (50/60/120/144 Hz...). Milkdrop
 * style presets (what libprojectM plays) advance their simulation once per
 * rendered frame and were authored for ~30 fps, so without a cap they run
 * refresh/30 times too fast.
 *
 * Usage: call EndFrame() once per Render(), AFTER the frame has been drawn and
 * with NO locks held. It sleeps until the next frame deadline.
 *
 * Deadlines are accumulated (not "last frame + period") so the long-term rate
 * is exact even when sleeps overshoot. If we fall more than one period behind
 * (window hidden, stall, breakpoint) we resynchronise instead of fast-forwarding.
 */
class CFramePacer
{
public:
  using Clock = std::chrono::steady_clock;

  CFramePacer() { SetTargetFps(30); }

  //! fps <= 0 disables pacing. Thread-safe.
  void SetTargetFps(int fps)
  {
    m_periodNs = fps > 0 ? (1000000000LL / fps) : 0;
  }

  //! Forget the current schedule (call when (re)starting). Render thread only.
  void Reset() { m_hasDeadline = false; }

  //! Sleep until the next frame is due. Render thread only.
  void EndFrame()
  {
    const std::chrono::nanoseconds period(m_periodNs.load());
    if (period.count() <= 0)
    {
      m_hasDeadline = false;
      return;
    }

    const auto now = Clock::now();
    if (!m_hasDeadline)
    {
      m_hasDeadline = true;
      m_deadline = now + period;
      // first frame after a (re)start: nothing to wait for yet
      return;
    }

    m_deadline += period;

    if (now >= m_deadline)
    {
      // Running late. Allow catching up by (at most) one frame, then resync.
      if (now - m_deadline > period)
        m_deadline = now;
      return;
    }

    // Coarse sleep, then yield-spin the last bit: sleep_until() can overshoot
    // by a whole OS timer tick (up to ~15 ms on some Windows setups).
    constexpr std::chrono::microseconds spin(1500);
    if (m_deadline - now > spin)
      std::this_thread::sleep_until(m_deadline - spin);
    while (Clock::now() < m_deadline)
      std::this_thread::yield();
  }

private:
  std::atomic<int64_t> m_periodNs{0};
  Clock::time_point m_deadline{};
  bool m_hasDeadline = false;
};
