#!/usr/bin/env python3
# FCP NASTRO - README (EN) e LEGGIMI (IT) per il setup Windows e l'archivio Linux, come PRECISION/installer/readme-xplat.py.
# Ogni installer contiene README, LEGGIMI e l'installer di FCP Factory (regola dell'ecosistema FCP).
#   python3 -I installer/readme-xplat.py   ->  installer/win/*.txt (a capo di Windows) e installer/linux/*.txt
# Copyright (C) 2026 Feliciano Chiriaco - AGPL-3.0-only
import os

HERE = os.path.dirname(os.path.abspath(__file__))

ABOUT_EN = """FCP NASTRO is a tape machine: it records your track on a calibrated tape model and plays it
back, with the console around it. Seven machines (from 1/2" 2-track mastering to cassette),
three speeds, three tape types, Drive, Bias, SOURCE/TAPE Mix, noise and wow & flutter, plus a
3-band console EQ and a compressor/limiter, each before or after the tape. Up to 16 channels
(7.1.4), A-D memories, 16 factory presets and the NASTRO SCOPE meters.
"""
ABOUT_IT = """FCP NASTRO e' un registratore a nastro: registra la traccia su un modello di nastro tarato e la
riproduce, con la console intorno. Sette macchine (dal 2 tracce da 1/2" da mastering alla cassetta),
tre velocita', tre tipi di nastro, Drive, Bias, Mix SOURCE/TAPE, fruscio e wow & flutter, piu' un EQ
da console a 3 bande e un compressore/limiter, ognuno prima o dopo il nastro. Fino a 16 canali
(7.1.4), memorie A-D, 16 preset di fabbrica e i misuratori NASTRO SCOPE.
"""

INSTALL_EN = {
    'win': """INSTALL
Run the setup and follow the steps. It installs the VST3 plug-in in
C:\\Program Files\\Common Files\\VST3, the shared folder that every DAW scans
(Ableton Live, REAPER, Cubase, Studio One, FL Studio, Bitwig...). Then rescan the plug-ins.
At the end the setup offers to install FCP Factory too: the free app to download and update all
FCP software, manuals, patches and tutorials. Its installer (FCP-Factory-win-setup.exe) also stays
in C:\\Program Files\\FCP NASTRO, next to this file, so you can install it later.
The setup is not signed (Beta). If Windows says "Windows protected your PC":
click "More info" > "Run anyway".
The plug-in window uses the web component of Windows 10 and 11 (WebView2), already present on
most computers. If the window stays empty, update Windows: the audio works anyway.
To remove NASTRO: Settings > Apps > FCP NASTRO > Uninstall.
""",
    'linux': """INSTALL
Extract this archive (double click, or in a terminal:  tar xzf <archive>.tar.gz ), then in the
extracted folder run:  ./install.sh
It copies the VST3 plug-in in ~/.vst3 (the folder REAPER, Bitwig, Ardour and the other DAWs scan).
Nothing is written outside your home folder. To remove it:  ./install.sh --uninstall
On Linux the plug-in shows the controls of your DAW (all parameters, automatable); the NASTRO
window comes in a next version.
YOUR EMAIL ON LINUX: the plug-in has no window to type it, so it takes the email you gave to
FCP Factory (or to FCP PRECISION). Start FCP Factory once and enter your email: in the same
folder there is FCP-Factory-linux-x86_64.AppImage (right click > Properties > Permissions >
"Allow executing as program", or  chmod +x FCP-Factory-*.AppImage ). Without an email the
plug-in lets the audio pass unchanged. On some distributions libfuse2 is needed
(Ubuntu/Debian: sudo apt install libfuse2).
""",
}

INSTALL_IT = {
    'win': """INSTALLAZIONE
Avvia il setup e segui i passi. Installa il plugin VST3 in
C:\\Program Files\\Common Files\\VST3, la cartella comune che tutte le DAW controllano
(Ableton Live, REAPER, Cubase, Studio One, FL Studio, Bitwig...). Poi fai ripetere la ricerca dei plugin.
Alla fine il setup propone di installare anche FCP Factory: l'app gratuita per scaricare e aggiornare
tutti i software FCP, i manuali, le patch e i tutorial. Il suo installer (FCP-Factory-win-setup.exe)
resta anche in C:\\Program Files\\FCP NASTRO, accanto a questo file, per installarlo piu' tardi.
Il setup non e' firmato (Beta). Se Windows dice "PC protetto da Windows":
clic su "Ulteriori informazioni" > "Esegui comunque".
La finestra del plugin usa il componente web di Windows 10 e 11 (WebView2), gia' presente
sulla maggior parte dei computer. Se la finestra resta vuota, aggiorna Windows: l'audio funziona lo stesso.
Per togliere NASTRO: Impostazioni > App > FCP NASTRO > Disinstalla.
""",
    'linux': """INSTALLAZIONE
Estrai l'archivio (doppio clic, oppure nel terminale:  tar xzf <archivio>.tar.gz ), poi nella
cartella estratta lancia:  ./install.sh
Copia il plugin VST3 in ~/.vst3 (la cartella che REAPER, Bitwig, Ardour e le altre DAW controllano).
Non scrive niente fuori dalla tua cartella home. Per toglierlo:  ./install.sh --uninstall
Su Linux il plugin mostra i controlli della DAW (tutti i parametri, automatizzabili); la finestra
di NASTRO arriva in una prossima versione.
LA TUA EMAIL SU LINUX: il plugin non ha una finestra per scriverla, quindi usa l'email che hai dato
a FCP Factory (o a FCP PRECISION). Avvia una volta FCP Factory e inserisci l'email: nella stessa
cartella c'e' FCP-Factory-linux-x86_64.AppImage (clic destro > Proprieta' > Permessi >
"Consenti l'esecuzione come programma", oppure  chmod +x FCP-Factory-*.AppImage ). Senza email
il plugin lascia passare l'audio senza toccarlo. Su alcune distribuzioni serve libfuse2
(Ubuntu/Debian: sudo apt install libfuse2).
""",
}

LEGAL_EN = """LICENSE
FCP NASTRO is free and open source software, released under the GNU Affero General Public
License version 3 (AGPL-3.0-only). Full text: LICENSE.txt inside the plug-in (Contents/Resources)
and at https://www.gnu.org/licenses/agpl-3.0.html.
You may use it for any purpose, also for commercial releases, without time limits and without
blocked features. If you modify it and distribute it (or offer it over a network), you must
release your changes under the same license and keep the credits to Feliciano Chiriaco Plugins.
Donations are voluntary (10 €, every FCP software 30 €, to the association MID SIDE APS) and
unlock nothing: they support the development and hide the support window.
Third-party components keep their own licenses (texts inside the plug-in, Contents/Resources):
VST3 SDK by Steinberg (MIT), WebView2 SDK by Microsoft (BSD-3, Windows only).
The software is provided "as is", without warranty of any kind.

YOUR EMAIL AND YOUR DATA
Who: Feliciano Chiriaco (Feliciano Chiriaco Plugins, felicianochiriaco.it) is responsible
for these data. Contact: felicianochiriaco[at]gmail.com
What: at the first start the plug-in asks for your email. With it it sends: the email, a random
code of this computer (not linked to the hardware), the version and the operating system.
Nothing else: your audio never leaves your computer.
Why: to know who uses the software, to recognise supporters (donations) and to send you
news about new versions (mailing list).
Where: in a private Google spreadsheet of Feliciano Chiriaco (Google acts as provider).
Your email is never sold or given to third parties.
Mailing list: you can unsubscribe at any time with the link at the bottom of every email.
Your rights: you can ask to see, correct or delete your data by writing to the contact
above. Without internet the software works anyway and sends the email later.

(c) 2026 Feliciano Chiriaco Plugins · https://felicianochiriaco.it/software-nastro.html
"""
LEGAL_IT = """LICENZA
FCP NASTRO e' software libero e open source, distribuito con la GNU Affero General Public
License versione 3 (AGPL-3.0-only). Testo completo: LICENSE.txt dentro il plugin
(Contents/Resources) e https://www.gnu.org/licenses/agpl-3.0.html.
Puoi usarlo per qualsiasi scopo, anche per uscite commerciali, senza limiti di tempo e senza
funzioni bloccate. Se lo modifichi e lo distribuisci (o lo offri in rete), devi rilasciare le
modifiche con la stessa licenza e mantenere i crediti a Feliciano Chiriaco Plugins.
Le donazioni sono libere (10 €, tutti i software FCP 30 €, all'associazione MID SIDE APS) e non
sbloccano niente: sostengono lo sviluppo e nascondono la finestra di sostegno.
I componenti di terzi mantengono le loro licenze (testi dentro il plugin, Contents/Resources):
VST3 SDK di Steinberg (MIT), WebView2 SDK di Microsoft (BSD-3, solo Windows).
Il software e' fornito "cosi' com'e'", senza garanzie di alcun tipo.

LA TUA EMAIL E I TUOI DATI
Chi: Feliciano Chiriaco (Feliciano Chiriaco Plugins, felicianochiriaco.it) e' il titolare
di questi dati. Contatto: felicianochiriaco[at]gmail.com
Cosa: al primo avvio il plugin chiede la tua email. Con essa invia: l'email, un codice casuale
di questo computer (non legato all'hardware), la versione e il sistema operativo.
Nient'altro: il tuo audio non lascia mai il computer.
Perche': per sapere chi usa il software, riconoscere chi sostiene (donazioni) e mandarti
le novita' sulle nuove versioni (mailing list).
Dove: in un foglio Google privato di Feliciano Chiriaco (Google come fornitore).
La tua email non viene mai venduta ne' data a terzi.
Mailing list: puoi disiscriverti in ogni momento con il link in fondo a ogni email.
I tuoi diritti: puoi chiedere di vedere, correggere o cancellare i tuoi dati scrivendo al
contatto qui sopra. Senza internet il software funziona lo stesso e invia l'email piu' tardi.

(c) 2026 Feliciano Chiriaco Plugins · https://felicianochiriaco.it/software-nastro.html
"""

for plat in ('win', 'linux'):
    d = os.path.join(HERE, plat)
    os.makedirs(d, exist_ok=True)
    nl = '\r\n' if plat == 'win' else '\n'
    for name, title, about, inst, legal in (
            ('README - License and privacy.txt', 'FCP NASTRO 1.0 · License and privacy', ABOUT_EN, INSTALL_EN[plat], LEGAL_EN),
            ('LEGGIMI - Licenza e privacy.txt', 'FCP NASTRO 1.0 · Licenza e privacy', ABOUT_IT, INSTALL_IT[plat], LEGAL_IT)):
        text = title + '\n' + '=' * len(title) + '\n\n' + about + '\n' + inst + '\n' + legal
        with open(os.path.join(d, name), 'w', encoding='utf-8', newline='') as f:
            if plat == 'win': f.write('\ufeff')
            f.write(text.replace('\n', nl))
    print('ok', d)
