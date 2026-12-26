# F1VE - Stand 26.12.2026, abends (3.6 ist draußen, klingt für ihn schlecht)

## Befund
- Einzelne Regler gegen die Take-5-Aufnahme: 6,3 dB (3.4) -> 2,5 dB (3.6). Echte Programme 000-009: 11,5 -> 10,3 dB, ohne
  Programm 009 (in 3.4 kaputt) sogar 9,9 -> 10,3 dB. Das Angleichen am INIT mit einem Oszillator bringt für echte Sounds nichts.
- Rund 1290 der 1754 Zeilen von dsp/Engine.cpp sind vom 25.11.2026, vor jeder Aufnahme; seither nur Werte nachgestellt.
- OBERBÜRGERMEISTER und PROBLEM 10 findet er gut: eigene Stimme mit VCM/Drift, Pegel mit Luft, kein Knacks am Tonanfang -
  nicht nach Reglerzahlen gebaut.
- DRIVE: in der Aufnahme +2,4 dB, Obertöne auf 0,1 dB gleich (ein Oszillator). F1VE macht das nach, hört sich nach nichts an.
- UNISON: rund 5 dB zu leise (pow(N,-0.25) bei frei laufenden Oszillatoren), betrifft Programme 002, 004, 006, 009.
- In der Aufnahme lief bei Programm 004 kein Arpeggiator: zum Vergleichen arp_on=0.

## Entscheidung 26.12.2026, 21:50: noch NICHT neu bauen
Er nimmt in den nächsten Tagen selbst einige Take-5-Patches auf (hat sie als SysEx) und schickt sie. Erst dann weiter: SysEx in
F1VE laden, dieselben Noten rendern, je Patch vergleichen, und danach entscheiden, ob der Klangkern neu kommt.

## Vorschlag (zurückgestellt, bis seine Patches da sind)
Neue Stimme auf Basis PROBLEM 10 / OBERBÜRGERMEISTER statt weiterem Nachstellen; Panel, Presets, SysEx, Sequencer bleiben;
Hüllkurven-, LFO- und Effektzeiten aus der Aufnahme bleiben. Maßstab: die zehn Programme und sein Ohr, nicht die Reglertabelle.
C0PYC4T später: statt INIT + ein Regler fertige typische Sounds (Bass, Pad, Brass, Sync, Unison, Drive mit zwei Oszillatoren).

Werkzeuge: `tests/twinscan/` (`cmp.py` Tabelle, `fair.py` Programme, `abl.py` schaltet je Funktion ab).
