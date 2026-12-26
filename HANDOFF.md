# F1VE - Stand 26.12.2026

- Branch `take5-twinscan`: Klang neu an die zweite TWIN-SCAN-Aufnahme des Take 5 angepasst (C0PYC4T 3.1, 1078 Schritte).
  Mittlerer Fehler über alle Schritte: 7,3 dB (3.5) -> 4,4 dB. Der PR trägt `hold`, bis das Hörbeispiel freigegeben ist.
- Werkzeuge: `tests/twinscan/` (Aufnahme mit F1VE nachrechnen, Fehler je Knopf, automatisches Einpassen; die TN-Werte in
  `tn_final.txt` stehen als feste Zahlen im Code).
- Offen: ganze Programme mit Arpeggiator, Sequencer und Modulationsmatrix (Fehler 5-20 dB, vor allem 004, 005, 008);
  für die Modulationsmatrix gibt es keine Messschritte. Chorus/Flanger/Phaser nur im Pegel angepasst.
- Nächster Schritt: nach der Freigabe `hold`/`test` weg, Release prüfen, Homepage/P0RT4L folgen von selbst.
