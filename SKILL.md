---
name: "snap2print"
description: "Wenn der Nutzer ein 3D-Teil vom Handy aus auf seinem Bambu Lab X2D drucken will: Maße aus Fotos, STL, geslicte 3MF, drei Ansichten, Beschreibung und den Weg über MakerWorld und Bambu Handy."
---

# snap2print: vom Foto zum Druck (Bambu Lab X2D)

Sprache: Deutsch, kurz (der Nutzer ist meist am Handy). Drucker: X2D mit Bauraumheizung. Standard: PLA, einfarbig. Ziel ist ein Komplettpaket in einem Durchgang.

## Kurzstart

„X2D, Fotos, PLA, Farbe“ genügt als Auftrag. Nur nachfragen, was wirklich fehlt (Zweck nur, wenn er die Form beeinflusst).

## Fotoanleitung (nur zeigen, wenn Fotos fehlen oder nicht reichen)

- Ein Foto senkrecht von oben, eines gerade von der Seite.
- Zollstock direkt am Teil, auf gleicher Höhe wie die gemessene Kante, mit sichtbarem Nullpunkt.
- Ganzes Teil im Bild, gutes Licht, ruhiger Hintergrund.
- Wichtige Passmaße zusätzlich als Zahl nennen.

## Ablauf

1. Maße ablesen, als Maßskizze zeigen, Unsicherheit nennen und auf das OK des Nutzers warten. Ohne OK keine Druckdatei.
2. STL erstellen.
3. Bambu Studio (Linux AppImage, ubuntu24.04) aus dem offiziellen GitHub-Release von bambulab/BambuStudio. Vor dem Download um Erlaubnis bitten, außer der Nutzer hat sie im Auftrag dieses Chats schon gegeben. Zuletzt genutzt: v02.08.02.61, ca. 219 MB. Mit `--appimage-extract` entpacken, fehlende Bibliotheken per apt nachinstallieren (u. a. libwebkit2gtk-4.1-0).
4. Alles Weitere in einem Befehl (dauert etwa 2 Minuten):
   `python3 <skill>/scripts/paket.py teil.stl --name "Teilname" --studio <pfad>/squashfs-root --aus <ordner>`
   Optionen: `--brim 0` (bei kompakten Teilen ohne Warping-Risiko), `--platte`, `--farbe R G B` (linear 0..1, Standard Orange).
5. Selbstkontrolle: Das Skript prüft geschlossene STL, Größe und Bauraumheizung aus. Zusätzlich selbst prüfen: Maße gegen die bestätigte Skizze, dünnste Wand mindestens 0,8 mm, alle drei Bilder ansehen. Überhänge und Stützen prüfen; das Skript aktiviert keine Stützen.
6. In der Beschreibung die TODO-Zeile ersetzen und den Titel ansprechend formulieren.
7. Senden: 3MF, Titelbild, Draufsicht, Seitenansicht, Beschreibung, STL.
8. Upload macht der Nutzer: makerworld.com im Handybrowser, neues Modell, 3MF als Druckprofil, die drei Bilder hochladen (Titelbild als Cover; laut Nutzer sind mindestens 3 Bilder nötig), Modell und Profil auf Privat. Danach in Bambu Handy öffnen, Platte und Filament prüfen, drucken.

## Lernschleife (nach dem Druck)

Um ein Foto des Drucks und eine kurze Rückmeldung bitten (Maße, Haftung, Warping, Passung). Daraus Änderungen an diesem Skill vorschlagen und erst nach dem OK des Nutzers übernehmen.

## Hinweise

- Die Bilder sind Darstellungen, keine Fotos; das dazusagen. Für ein öffentliches Druckprofil verlangt MakerWorld ein Foto des echten Drucks.
- Vor dem Start aus der Ferne muss die Druckplatte leer sein.
- Nie nach Passwörtern fragen; Anmeldung und Veröffentlichen macht der Nutzer.
- Nicht behaupten, etwas sei erprobt, solange noch nicht gedruckt wurde.
