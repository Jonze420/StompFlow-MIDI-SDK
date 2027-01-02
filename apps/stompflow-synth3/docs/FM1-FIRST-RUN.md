# Before MWAVE goes on a real FM-1

Status, 2027-01-01, version 1.3.0: compiled with JieLi's own compiler (private Replit workspace, every source file checked by
SHA-256). `ready/mwave-fm1-UNTESTED.fwsc`, 617,792 bytes, identity FM-1_420700, SHA-256
e09192111eb71ea00ac6790d50ddda6cb66da47535a3fc60ec720d31be773c95. Code 184,644 bytes; RAM 56,400 of 98,304; pool 289,412 of 344,064.
SOURCE: version 1.2.0 started in an emulator (the owner's report). UNVERIFIED: 1.3.0 in an emulator, either version on a real FM-1,
and its CPU load there: with everything on, 1.3.0 needs more than 1.2.0 (the 303 and the pad cost most).
Sounds and patterns saved by 1.2.0 are not carried over.

1. The file's SHA-256 is the one above (or you built your own: GitHub > Actions > "Build MWAVE").
2. Start that file in an emulator first: joakimeriksson.github.io/fm1-emu in a browser, or
   github.com/simonjohansson/fm1-emulator on a computer. Stop if it doesn't start.
3. You have your M-Flasher backup (1,048,576 bytes; SHA-256 starts 21d45320) and know the way back: official V15 from The
   Firmware Hub, or hold OCT- at power-on, or M-Flasher.
4. Battery full, data cable, nothing else using MIDI. Your unit's flash chip is 0xB36014 (the newer one): the build's
   firmware.json must list it under hardware.flash.
5. Install. Check in this order: screen, a key, MASTER, the CPU number (bottom right: below 85 with six keys held and PLAY
   on), SAVE then power off and on, USB MIDI, Bluetooth, USB audio, and last: install another firmware and come back.
6. Write down what happened with the unit, the .fwsc's SHA-256 and the date. Only then tag a release.
