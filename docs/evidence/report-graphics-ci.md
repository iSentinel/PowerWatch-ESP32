# V5 graphics QA
- 014973b, b345212 and 8cc9ba50131fc50b53d762f7f530e1acf1d6c4ce: all three CI jobs PASS.
- 8cc9ba50131fc50b53d762f7f530e1acf1d6c4ce, run 46574242078: diagnostic artifact independently verified (integrity/layout, not signed), application 1110768 bytes, SHA256 7361b21a60cf7a5df262662cb11af553a4eb9911683c48f44b44f6db731c725c. Scratch removed.
- c95fec4: provisional 720x480 three-phase row renderer, restricted Ukrainian font, synthetic data only; full host regression PASS.
- 5e442d7: exact successful PNG size 181551 bytes, independent graphics fixtures PASS; denied linked smoke, target CI must be confirmed separately.
- Decoded index-pixel golden SHA256: a0e483502f093d1ceee5d2f2ace0eaaa5e04851d99cb3aeee6812c541155300c.
- No actual history, SD writes, Telegram media requests, device flashing or final visual acceptance. Target stack/heap and real timestamp input remain open.

https://github.com/iSentinel/PowerWatch-ESP32/actions/runs/46574242078
