# V5 graphics QA
- 014973b, b345212 and 8cc9ba50131fc50b53d762f7f530e1acf1d6c4ce: all three CI jobs PASS.
- 8cc9ba50131fc50b53d762f7f530e1acf1d6c4ce, run 46574242078: diagnostic artifact independently verified (integrity/layout, not signed), application 1110768 bytes, SHA256 7361b21a60cf7a5df262662cb11af553a4eb9911683c48f44b44f6db731c725c. Scratch removed.
- c95fec4: provisional 720x480 three-phase row renderer, restricted Ukrainian font, synthetic data only; full host regression PASS.
- 5e442d7: exact successful PNG size 181551 bytes, independent graphics fixtures PASS; denied linked smoke, target CI must be confirmed separately.
- Decoded index-pixel golden SHA256: a0e483502f093d1ceee5d2f2ace0eaaa5e04851d99cb3aeee6812c541155300c.
- No actual history, SD writes, Telegram media requests, device flashing or final visual acceptance. Target stack/heap and real timestamp input remain open.

https://github.com/iSentinel/PowerWatch-ESP32/actions/runs/46574242078

## Elapsed-time chart and offline multipart
- c95fec4, 5e442d7 and 6d38ae87e62922c3d53bd45207252ac22a580a26: all three CI jobs PASS.
- 6d38ae87e62922c3d53bd45207252ac22a580a26, run 46575815187: independently verified diagnostic artifact (integrity/layout, not signed), application 1115872 bytes, SHA256 fb9bdc70ca81ce9460a59cb8181bff6d50805fe6454360ef3b6ea67c76c6a4e9. Scratch removed.
- bfb45c5: elapsed-second axis, long-gap cutoff, same-column rendering, seven-day bounds and two independent golden fixtures. Full host regression PASS.
- bafc086: offline sendPhoto multipart, exact body length 181906 bytes for synthetic chat -123, pre-emission boundary scan, bounded immutable snapshot, sink-failure and independent MIME/PNG decode PASS.
- Timed decoded pixel SHA256: 3cad066935702bbcc3382fc26c24381fba6a6f7a2b4b88ae0cf0332992ae17f8.
- Latest target CI pending at collection. No real history, SD writes, media requests, token, device flashing or final visual acceptance. Media delivery operation binding and edit policy remain open.

https://github.com/iSentinel/PowerWatch-ESP32/actions/runs/46575815187
