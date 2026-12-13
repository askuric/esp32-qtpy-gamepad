#ifndef RECORDER_H
#define RECORDER_H

// Record and replay joystick driving.
//   START  : start recording (eyes purple), press again to stop (stops by itself after MAX_RECORD_MS)
//   SELECT : replay the recording (eyes cyan), press again or move the joystick to stop
// Only the joystick is recorded (as it was sent to the robot), with its timing.

#define MAX_RECORD_MS 15000
#define MAX_RECORD_EVENTS 600

struct JoyEvent {
  uint16_t t_ms;  // time since recording started
  uint8_t x, y;
};

JoyEvent rec_events[MAX_RECORD_EVENTS];
uint16_t rec_count = 0;
uint16_t rec_length_ms = 0;
bool recording = false;
uint32_t rec_start_ms = 0;

uint8_t sent_x = 100, sent_y = 100;  // last joystick value sent to the robot

bool playing = false;
uint32_t play_start_ms = 0;
uint16_t play_index = 0;

void addRecordEvent(uint32_t t, uint8_t x, uint8_t y) {
  if (rec_count < MAX_RECORD_EVENTS) rec_events[rec_count++] = {(uint16_t)t, x, y};
}

void stopRecording() {
  if (!recording) return;
  recording = false;
  rec_length_ms = (uint16_t)min<uint32_t>(millis() - rec_start_ms, MAX_RECORD_MS);
  addRecordEvent(rec_length_ms, 100, 100);  // end with the robot stopped
  applySpeed();                             // eyes back to the speed colour
  Serial.printf(">> Recording stopped: %u ms, %u events\n", rec_length_ms, rec_count);
}

void startRecording() {
  recording = true;
  rec_count = 0;
  rec_start_ms = millis();
  addRecordEvent(0, sent_x, sent_y);  // where the joystick is right now
  writeSettings(0xFF, 0x00, 0xFF);  // purple eyes while recording
  Serial.println(">> Recording...");
}

// Call whenever a live joystick value is sent to the robot
void recordJoystick(uint8_t x, uint8_t y) {
  sent_x = x;
  sent_y = y;
  if (!recording) return;
  uint32_t t = millis() - rec_start_ms;
  if (t >= MAX_RECORD_MS || rec_count >= MAX_RECORD_EVENTS - 1) {
    stopRecording();
    return;
  }
  addRecordEvent(t, x, y);
}

void stopPlayback() {
  if (!playing) return;
  playing = false;
  sendStop();
  applySpeed();
  Serial.println(">> Playback stopped");
}

void startPlayback() {
  if (rec_count == 0) {
    Serial.println(">> Nothing recorded yet");
    return;
  }
  playing = true;
  play_index = 0;
  play_start_ms = millis();
  writeSettings(0x00, 0xFF, 0xFF);  // cyan eyes while playing
  Serial.println(">> Playing...");
}

// Call from loop() while playing: sends the recorded values at their time
void handlePlayback() {
  if (!playing) return;
  uint32_t t = millis() - play_start_ms;
  while (play_index < rec_count && rec_events[play_index].t_ms <= t) {
    sendJoystickData(rec_events[play_index].x, rec_events[play_index].y);
    play_index++;
  }
  if (play_index >= rec_count) stopPlayback();
}

// Call from loop(): ends a recording that reached the maximum length
void handleRecordTimeout() {
  if (recording && (millis() - rec_start_ms) >= MAX_RECORD_MS) stopRecording();
}

void onRecordButton() {
  if (playing) stopPlayback();
  if (recording) stopRecording();
  else startRecording();
}

void onPlayButton() {
  if (recording) stopRecording();
  if (playing) stopPlayback();
  else startPlayback();
}

#endif
