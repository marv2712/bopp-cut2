# BOPP-CUT: so kommst du zum fertigen Plugin (VST3)

1. Kostenloses Konto auf github.com anlegen und ein neues, leeres Repository erstellen (Public).
2. Den **Inhalt** dieses Ordners hochladen (Source, Resources, .github, CMakeLists.txt), per "uploading an existing file".
   Der Ordner `.github` ist versteckt: Windows Explorer "Ausgeblendete Elemente" einschalten, Mac: Cmd+Shift+Punkt.
3. Im Repository auf "Actions" klicken. Der Build startet automatisch (ca. 10-20 Minuten, grüner Haken = fertig).
4. Auf den fertigen Durchlauf klicken, unten bei "Artifacts" die Version für dein System laden und entpacken.
5. `BOPP-CUT.vst3` kopieren nach:
   - Windows: C:\Program Files\Common Files\VST3
   - Mac: /Library/Audio/Plug-Ins/VST3  (bei Sicherheitswarnung: Rechtsklick > Öffnen)
6. In der DAW einen Plugin-Scan starten.

Fehler im Build? Auf den roten Schritt klicken, die Fehlermeldung kopieren und weitergeben.
