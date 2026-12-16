# Vanaf een MacBook meekijken op Windows

De Windows-pc deelt het scherm. De gast opent Shimano op de MacBook in Safari of Chrome. De [macOS-app (DMG)](https://github.com/ewatylerdurden/TailScale-RDP-Shimano/releases/download/v2.2.0-shimano.1/TailScale-RDP-Shimano-macOS-arm64.dmg) is alleen nodig als je het scherm van de Mac zelf wilt delen.

**Let op voor je begint.** Zodra de gast netwerktoegang heeft, kan die mogelijk direct meekijken en tussen schermen wisselen. Sluit privévensters op **alle** schermen en zet meldingen stil. Ook geluid kan meekomen. De timer en de goedkeuringsknop uit de demo werken nog niet in de app.

## 1. Bereid de MacBook voor

1. Installeer [Tailscale voor macOS](https://tailscale.com/docs/install/mac) en log in met je eigen account. Controleer in de menubalk of Tailscale verbonden is.
2. Optioneel kun je de [browsercheck downloaden](https://github.com/ewatylerdurden/TailScale-RDP-Shimano/raw/refs/heads/main/docs/Shimano-MacBook_17-12_0010.html). Open het bestand in de browser en kies **Controleer mijn browser**. De controle blijft op je apparaat en test geen verbinding met de pc.
3. Als gast hoef je geen toestemming voor schermopname of bediening van de Mac te geven. Vraag de eigenaar om de privékoppelingen uit stap 2.

## 2. Geef de gast toegang vanaf Windows

**De eerste link geeft netwerktoegang.** Sla dit deel over als de gast al toegang heeft. Deel de pc alleen met iemand die je vertrouwt. Afhankelijk van je netwerkregels kunnen ook andere diensten op deze pc bereikbaar worden. Controleer daarom eerst je toegangsregels.

1. Open [Machines in Tailscale](https://console.tailscale.com/admin/machines). Zoek de Windows-pc en kies **Share → Copy invite link**.
2. Laat **Reusable link** uit. Stuur de uitnodiging rechtstreeks aan je gast. De gast accepteert die met het eigen Tailscale-account. Controleer daarna in **Share** wie de uitnodiging heeft geaccepteerd. De gast moet de uitnodiging in het eigen netwerk mogen accepteren. Zie [wie een uitnodiging mag accepteren](https://tailscale.com/docs/features/sharing).
3. **Eenmalig betekent één keer accepteren.** De toegang blijft daarna geldig tot je die intrekt.

**De tweede link opent het beeld.** Kies op Windows in Shimano het tabblad **Tailscale** en klik op **Copy Link**. Stuur die HTTPS-link privé naar de gast. Houd beide links en de QR-code buiten GitHub en openbare chats.

![Voorbeeld van het Windows-venster met de knop Copy Link en fictieve apparaten](assets/shimano-main.png)

## 3. Test samen het beeld

1. Open op de Windows-pc het [testbestand](Shimano-MacBook_17-12_0010.html) lokaal en kies **Toon testbeeld**. Bij verminderde beweging kies je ook **Start stip**. Andere schermen blijven bereikbaar.
2. Open op de MacBook de tweede link in Safari of Chrome. Controleer bij een melding over het certificaat eerst het adres met de eigenaar. Ga bij een waarschuwing niet verder.
3. Ziet de gast de stip bewegen? Pauzeer hem op Windows en vraag of de gast dat ziet. De afbeelding hieronder is een stilstaand voorbeeld uit een lokale videoproef in Edge.

![De viewer ontvangt het 1440 × 900-testbeeld met de werkbalk bovenaan](assets/shimano-viewer_17-12_0010.png)

In de werkbalk kies je het beeldscherm, de kwaliteit en het geluid. Open de schuifregelaars bij **Maxxing** of **Data Saver** voor **Theme**. Voor een vaste snelkoppeling vanaf macOS Sonoma 14 kun je in Safari op de geopende viewer **Archief → Voeg toe aan Dock** kiezen. [Apple legt uit hoe een webapp werkt](https://support.apple.com/nl-nl/104996).

## 4. Houd zelf de bediening

Controleer op Windows wie er verbonden is. Laat **Muis** en **Toetsenbord** uit voor alleen meekijken. Voor een bedieningstest open je een leeg Kladblok-venster. Sta één functie tegelijk toe en controleer samen dat de andere uit blijft. Kies **Bediening uitzetten** om beide weer te blokkeren.

![Compact Windows-gastvenster met aparte schakelaars voor muis en toetsenbord](assets/shimano-windows.png)

## 5. Stop de sessie en trek tijdelijke toegang in

1. Klik op Windows op **Stop sessie**. Alleen het gastvenster sluiten laat het beeld actief. Laat de gast het tabblad sluiten.
2. Sluit Shimano via het pictogram bij de Windows-klok met **Quit**. Dit stopt de host voor alle gasten. Als automatisch starten aanstaat, kan de host bij de volgende aanmelding weer starten.
3. Trek een tijdelijke uitnodiging in via **Machines → je pc → Share → … → Revoke invite**. Controleer of de gast uit de lijst is verdwenen. [Handleiding van Tailscale](https://tailscale.com/docs/features/sharing)
4. Controleer samen dat de gast via de oude link geen beeld meer krijgt. Had de gast al andere netwerktoegang? Laat de host dan uit tot de beheerder die toegang heeft gecontroleerd.

![De viewer meldt dat de eigenaar de sessie heeft gestopt. Reconnect blijft zichtbaar zolang het tabblad openstaat.](assets/shimano-ended_17-12_0010.png)

## Als de verbinding hapert

| Wat je ziet | Wat je kunt controleren |
| --- | --- |
| Het adres opent niet | Controleer Tailscale op beide apparaten, de geaccepteerde uitnodiging en de volledige HTTPS-link uit **Copy Link**. |
| Het venster opent, maar het beeld blijft zwart | Probeer een actuele tweede browser. Laat de beheerder ook het UDP-verkeer voor de videostream binnen Tailscale controleren. |
| Wel beeld, geen bediening | Dat is de beginstand. De eigenaar bepaalt per sessie of muis of toetsenbord aan mag. |
| Het beeld komt terug na stoppen | Sluit de host en controleer of de tijdelijke netwerktoegang echt is ingetrokken. |

[Terug naar TailScale RDP Shimano](../README.md)
