## CAudioManPlayStateFront (`AudioManPlayStateFront.cpp`), `0x000EB7AB`–`0x000EBFC5`

### Bounds and contents
- **observed** Between CAudioManPerformanceFront's unit and CAudioManVoiceFront's
  (`0x000EBFC6`). 26 functions: 25 PON_FUNCs plus the generated scalar deleting
  destructor `0x000EBFAA`.
- **observed** CAudioManPlayStateFront (`0x38` bytes, base CAudioManPlayState,
  vftable `0x0029A108`, 9 slots; `setup()` with the game's callback is a new
  virtual, slot 7) mirrors a back-end play state (a wave playing on a voice).
  Performance commands to the back end (type 2), each with the back end's
  handle: 0 play (handle, wave's back-end handle, voice, paused), 1 stop,
  2 release, 3 pause, 4 resume, 5 enqueue (handle, wave), 6 dequeue.
- **observed** A pause that arrives while the play request is on the way is
  remembered and sent when the back end reports playing (with the queued wave).
  `update()` runs the state handlers until the state settles; a failure moves
  the play state to the failed state, a second one purges it; a play state back
  in the idle state is shut down. `shutdown()` stops, then polls `update()` once
  per 60 Hz frame until idle, releases the back-end play state and returns the
  voice to the bank.
- **observed** `operator==` (`0x000EB872`) is one folded body with the
  CNP3*Instance slot-26 comparison; it is defined here.

### Status
- **complete** all 26 VALIDATED.
- Names: class and the messages' methods ("::operator=()", "::setup()",
  "::onEnqueueFailed()", "::onDequeued()", "::enqueue()", "::dequeue()",
  "::onPlaying()", "::stateReady()", "::update()"); states and events
  descriptive.
