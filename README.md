<p align="center"><img src="site/banner.png" alt="DropGoblin: the goblin that sniffs out free games. Three app windows: free games, deals and subscriptions"></p>

<h1 align="center">DropGoblin</h1>

<p align="center">
  <a href="https://github.com/Bnickbr/DropGoblin/releases/latest"><b>Download for Windows or Linux</b></a> ·
  <a href="#how-to-use-it">How to use it</a> ·
  <a href="https://github.com/Bnickbr/DropGoblin/issues">Report a problem</a>
</p>

<p align="center">
  <img src="https://img.shields.io/badge/Windows-10%20%7C%2011-6FDB4C?labelColor=3A2A1E" alt="Windows: 10 | 11">
  <img src="https://img.shields.io/badge/Linux-.deb%20%7C%20.rpm-6FDB4C?labelColor=3A2A1E" alt="Linux: .deb | .rpm">
  <img src="https://img.shields.io/badge/Version-0.30.1-6FDB4C?labelColor=3A2A1E" alt="Version: 0.30.1">
  <img src="https://img.shields.io/badge/License-MIT-6FDB4C?labelColor=3A2A1E" alt="License: MIT">
  <img src="https://img.shields.io/badge/Languages-EN%20%7C%20ES%20%7C%20FR%20%7C%20IT%20%7C%20PT-6FDB4C?labelColor=3A2A1E" alt="Languages: EN | ES | FR | IT | PT">
</p>

<p align="center">
  <img src="https://img.shields.io/github/stars/Bnickbr/DropGoblin?color=6FDB4C&labelColor=3A2A1E" alt="Stars">
  <img src="https://img.shields.io/github/downloads/Bnickbr/DropGoblin/total?color=6FDB4C&labelColor=3A2A1E" alt="Downloads">
  <img src="https://img.shields.io/github/v/release/Bnickbr/DropGoblin?color=6FDB4C&labelColor=3A2A1E" alt="Latest">
</p>

<p align="center"><b>English</b> · <a href="README.pt-BR.md">Português</a></p>

<p align="center">Written by <a href="#credits"><b>Claude</b></a>, Anthropic's AI, from an idea by <a href="https://github.com/Bnickbr"><b>Bnickbr</b></a>, who directed the project</p>

**The goblin that sniffs out free games.** A small app for Windows and Linux that sits next to the clock, tells you when a paid game becomes free on Epic, GOG, Steam, Ubisoft, itch.io or IndieGala, and opens the right page so you can claim it. It also compares the price of the games you pick on Steam and Epic, reminds you about the Prime games on Luna and tells you what's new on Game Pass and PS Plus. Available in English, Spanish, French, Italian and Brazilian Portuguese.

It is also an experiment with [Blood](https://github.com/anomalyco/blood), a new language designed to be written by AI.

> **First public version, December 31, 2026.** The app and the installer work in tests on one Windows PC. The Linux version was tested on GitHub's test machines, not yet on a person's computer. If something goes wrong, please [open an issue](https://github.com/Bnickbr/DropGoblin/issues).

<p align="center"><img src="aplicativo/window.png" width="576" alt="App window: the goblin peeks over a treasure map that lists the games free right now, with the history below"></p>

## How to use it

On Linux, see [Installing on Linux](#installing-on-linux). On Windows:

1. Open `DropGoblin-Setup.exe`. You do not need to be an administrator.
2. Windows may say "Windows protected your PC", because the installer has no paid signature. Click **More info**, then **Run anyway**.
3. Choose the language: English, Spanish, French, Italian or Portuguese. It applies to both the installer and the app.
4. Done. The app checks the stores once a day and sends a notification when there is something new.

**It stays out of your way.** When Windows starts, only the goblin shows up, next to the clock. The window opens when you click it or when a new game appears, with the sound of a treasure chest opening. It comes up on top of other windows but does not interrupt your typing. If something is full screen or the PC is locked, it waits until you are back.

**Last call.** If a game ends in less than a day and you have not opened its page from the app, the window comes up one more time, with a notification. This happens only once per promotion. Click **Got it** on games you claimed some other way, and it stays quiet about them. Luna games have no last call, because the app does not know when they end.

| You want to | Do this |
|---|---|
| See the list | Click the goblin or the notification |
| Claim a game | Click **Grab it** next to the game. You claim it on the store page, with your own account |
| Put away a game you claimed | Click **Got it**. The game leaves the map and goes into the chest |
| Undo that, or see what you have | Click **Chest**, next to **Past finds**, and uncheck the game |
| See older finds again | Click a line under **Past finds** to open its page |
| Check right away | Click **Sniff now** |
| Choose the stores | Click **Settings** and pick only the ones you use. It is also in the icon's right-click menu |
| Hide DLC | In **Settings**, uncheck **Show DLC** |
| Choose the time of the daily hunt | Click **Settings**, then **Daily hunt**. Scroll the numbers, drag them or type |
| Put the window away | Close it with the X. The app stays next to the clock |
| Open the goblin's menu | Right-click the icon. It has **Open**, **Sniff now**, **Settings**, **About** and **Exit**, and shows when the last hunt was |
| Turn off the sounds, the goblin's movement or his chat | In **Settings**, click **Sounds, movement and chat…** and uncheck what you don't want |
| See the version and who made it | Click **About**, in the icon's menu or in **Settings**. It has a button to this page |
| Quit | Right-click the icon, then **Exit** |
| Turn automatic start on or off | Use **Start with Windows** in the window |
| Change the language | Run the installer again and pick another one. Your list and history stay |

## Installing on Linux

1. Download the file for your system: `DropGoblin-Linux.deb` for Ubuntu, Linux Mint and Debian, or `DropGoblin-Linux.rpm` for Fedora.
2. Double-click it and choose **Install**. The system may warn that the file does not come from its own store, and it asks for your password.
3. Open **DropGoblin** from the applications menu. From then on, it starts with the computer. To turn that off, uncheck **Start with the computer** in the window.

You need a 64-bit Intel or AMD computer with Ubuntu 22.04, Linux Mint 21, Debian 12, a current Fedora, or anything newer. The app speaks the language of your system, or English if it is not one of the five.

**No icon next to the clock?** The standard desktop on Fedora and Debian (GNOME) does not show these icons. The app still runs and sends notifications. To see the window, open DropGoblin from the applications menu. To close it for good, right-click it there and choose **Quit**. If you want the icon, install the [AppIndicator extension](https://extensions.gnome.org/extension/615/appindicator-support/).

**What is different from Windows:** on most desktops, the icon's menu has the same items but the look of the system. The goblin's own menu shows up on KDE.

To uninstall, use your system's app store or software manager. Your data stays in `~/.local/share/DropGoblin`: delete that folder if you do not want it.

## Coming soon

When Epic has already announced the next free game, it appears at the end of the map in the **Free** tab, with a closed chest and the date. The **View** button opens the page, but you can't claim the game yet.

- **The goblin only alerts you once the game is free,** on the daily hunt. The announcement is not a notification and doesn't count as a treasure.
- **"Should be free by now"** means the announced time has passed and the app hasn't confirmed it yet. Click **Sniff now**.
- **"Mystery Game"** is the name Epic itself uses when it hides which game it is.
- **Only Epic** gives the app this information, and there isn't always something announced.

## The chest

The chest adds up the regular price of the games you marked with **Got it**. The app cannot see your account: it only knows what you mark.

- **Where the price comes from:** the store itself, when it gives one. Otherwise, the full Steam price in your country, if Steam sells a game with the same name.
- **With no known price,** the game goes into the chest but not into the total. This is common with small games.
- **Different currencies** are shown separately, with no conversion.
- **If a game in the chest becomes free again,** the app does not alert you.

## Watching for a deal

<p align="center"><img src="aplicativo/deals.png" width="576" alt="Deals tab: the goblin looks through a magnifying glass, and each game has a tag with its discount"></p>

In the **Deals** tab, the goblin grabs a magnifying glass and compares the price of the games you pick. Each game has a button for Steam, one for Epic and one for GOG, and **green is the best price**.

1. Type the name of the game, or paste its Steam link, and click **Watch**.
2. If more than one game matches, choose from the list that opens.
3. Done. It tells you when the discount reaches 50%.

**Want a different discount?** Click the game and pick from 25% to 90%. That is also where you stop watching it.

**Prefer a price?** In the same place, type how much you want to pay, like 30 or 29.90, and click **Tell me**. The alert comes when the cheapest store charges that or less, whatever the discount. Picking a discount again replaces the price.

- **The tag turns red** when the game reaches the discount or the price you asked for. Good deals move to the top of the list.
- **You get one alert per sale,** with a notification and the window open on this tab. If the discount grows, or the price drops further when you asked for a price, it alerts you again.
- **The lowest final price wins,** not the biggest discount. The big button opens the cheapest store, and the alert names it. If they tie, Steam comes first.
- **Game names are always in English,** whatever language the app is in, because that name is the same in every store. Only the price depends on your country.
- **When Epic says "not found",** the game may not be there or may have another name. Click its button to search, copy the link to the game's page, click the game here and choose **Paste the game's Epic link**. The app reads what you copied only at that moment.
- **On GOG, the button just opens the store,** with no price. Its rules forbid programs from looking it up.
- **The price** is for the country set in Windows. The app looks at it during the daily hunt. A sale that starts and ends between two hunts goes unnoticed.
- **Price history in your currency:** from the day you add a game, the app writes down its lowest price between Steam and Epic. When you click the game, it can say "It's the lowest price in 3 months" or "It was $18.49 on Steam on Jan 12". It needs at least 7 days and one price change before it says a price is the lowest. The history stays on your PC, and it only knows the days the app looked.
- **Until there is history,** the lowest price ever seen comes from [CheapShark](https://www.cheapshark.com) and covers several PC stores in the United States. You see it when you click a game. The app shows how much lower it was than today's price there. The difference in your country may not be the same.
- **The Steam button** opens the offer through CheapShark's address when there is a discount. That is their condition for providing the data.
- **There is room for 50 games.** You pick them from Steam, so a game sold only on Epic cannot be on the list yet.

## What's new in your subscriptions

<p align="center"><img src="aplicativo/subscriptions.png" width="576" alt="Subscriptions tab: the games that arrived, with a button for each store, and below them the choice of what you subscribe to"></p>

<p align="center"><sub>In this picture, drawn chests stand in for the game covers. The app shows the covers.</sub></p>

In the **Subscriptions** tab, you pick what you subscribe to and the goblin tells you what's new. Everything starts unchecked, and nothing is downloaded until you pick it.

| Pick | The goblin shows |
|---|---|
| **Game Pass** | The games Xbox announced, with the date, the cover and where they run. "Now on Premium" is a game that only a pricier plan had |
| **PS Plus** | The monthly and catalog games, as published by the site Adrenaline |
| **Humble Choice** | One reminder a month, with a button to the official page. It does not list the games |

- **The buttons** open the game in each store: Xbox or PS Store always, Steam and Epic only when the app found a game with the same name there. The Xbox and PS Store ones open the store's search with the name already typed.
- **PC games only** hides Game Pass games that don't run on a PC.
- **The alert** comes with the daily hunt, as a notification only. The window does not open by itself, and none of this goes into the chest: a subscription game is not yours to keep.
- **Each game stays on the list for 45 days,** counted from the day it arrives.
- **Covers** belong to the companies behind the games. The app gets them from Steam and Epic and keeps them only on your PC. When there is no cover, it says so.
- **PS Plus games can be missed** if the PC is off for more than two days, because Adrenaline's feed is short. The list is the Brazilian one.

## The goblin

![The goblin looks around, then grins when a game shows up](aplicativo/goblin.gif)

**It reacts.** About once a minute, at random, the goblin peeks to a side, blinks, winks or chuckles. When a new game shows up, it grins and keeps grinning until the window opens. It stays still if animation effects are off in Windows.

**It chats.** At most once a day, a speech bubble shows up by the clock and goes away after 8 seconds. It can be a light joke about games, a question about a game that has been in your chest for two weeks or more, or how much you have collected so far. There are 503 jokes, and none repeats until all of them have been told. The bubble makes no sound, does not take the keyboard from you, and stays away in full screen or with "Do not disturb" on. Click it to close it sooner.

**Is a translation off?** The Spanish, French and Italian texts were written by AI and have not been checked by native speakers yet. Corrections are welcome.

**Can't find the icon?** Windows 11 hides new icons behind the `^` arrow. Drag the goblin next to the clock.

**With "Do not disturb" on,** the notification does not pop up. It waits in the notification center, which opens when you click the clock. The window still opens, but without sound.

**Want more peace?** Open **Settings**, then **Sounds, movement and chat…**. You can turn off the sounds, the goblin's movement, his chat, or everything.

**When it checks:** once a day. In automatic mode this is 17:00 UTC, because Epic changes its games shortly before that. In **Settings** you can pick another time, on your PC clock. If it is before the change, new Epic games only show up on the next day's hunt. If the PC is off at the chosen time, it checks when you turn it on. If a store does not answer, it tries again every 15 minutes and tells you after the third failure in a row.

**Keyboard:** Tab moves between buttons. The arrow keys, Page Up, Page Down, Home and End move through the lists. Enter or Space presses the button. Ctrl+Tab switches tabs, F5 checks right away and Esc closes the window.

**High contrast:** when it is on in Windows, the window drops the artwork and uses the standard Windows look.

**Memory use:** about 12 MB of memory next to the clock and 28 MB with the window open. It uses no CPU while waiting. Measured on one PC.

**Security:** it only opens `https` links that passed a check, trims odd names coming from the stores, and never asks for a password, an account or administrator rights.

**New version:** along with the daily hunt, the app asks GitHub for the latest version. If there is a newer one, it sends a notification and shows **Get version** below "Start with Windows". The button opens the download page. The app never downloads or installs anything by itself.

The app does not use your accounts. Its data stays in `%LOCALAPPDATA%\DropGoblin`, and the uninstaller asks whether you want to delete it.

## What it shows

The app only alerts you about what it has confirmed in the store itself. GOG and IndieGala are the exceptions: their rules forbid programs from looking, so their free games come from GamerPower, and the list says so. On Epic and Steam, it uses the country set in Windows.

| Store | On by default? | Notes |
|---|---|---|
| Epic and Steam | Yes | |
| GOG | Yes | Announced by GamerPower and not confirmed in the store. The button opens GamerPower's page, which leads to GOG |
| Ubisoft | Yes | It gives games away a few times a year. Trials, demos and games that are always free are left out |
| itch.io | No | It has many small games, almost every day. Only paid games at 100% off are included, because you keep those in your account |
| IndieGala | No | Mostly small games. Announced by GamerPower, like GOG, and almost always without an end date. With no end date, there is no last call |
| Prime Gaming (Luna) | Yes | Only a reminder and a monthly list, as explained below. If you do not have Prime, turn it off |

**Turned a store on?** The app checks right away. **Turned one off?** Its games leave the list, but your history stays.

**Only want full games?** Uncheck **Show DLC** in **Settings**. DLC leaves the list and sends no alert. If the source does not say what an item is, it still shows up. The games you watch in Deals do not change.

**Ubisoft has not been proven with a real giveaway yet.** There was none on December 31, 2026. The app looks for the type "Giveaway", which appears in the code of the store's page.

**What "not confirmed" means:** GamerPower announced it, but the app could not confirm it in the store. It does not appear in the window. It goes to `%LOCALAPPDATA%\DropGoblin\last-check.txt`. It may be a key given away by another site, an item that is always free, or a promotion the store does not list.

**On GOG, claiming signs you up for marketing emails.** The store's button said so on December 30, 2026, and the window reminds you when you open the page.

**DLC needs the base game.** The app does not check whether you own it.

### Prime games on Luna

The app **does not confirm anything on Luna**. It does two things:

- **Weekly reminder:** every Friday, it alerts you and adds a link to the [claim page](https://luna.amazon.com/claims/home). If the PC is off on Friday, it alerts you at the next check.
- **Monthly list:** when the site [Adrenaline](https://www.adrenaline.com.br) publishes the list, the games appear in the window, with dates and where to claim each one. It is a Brazilian site, so the list may differ in your country.

The app reads Adrenaline's public feed, which only keeps about two days of news. If the PC is off for longer, it can miss the list. The weekly reminder covers that gap.

Claiming requires a Prime subscription. Some games give you a code to use in another store, and that part is up to you.

## Automatic claiming

Automatic claiming is planned for a future test, and it will be off by default. Epic's terms have a rule against bots, and Steam's forbid automation. Details are in the [plan](PLANO.md#o-que-dizem-os-termos), in Portuguese.

### Limits the app respects

- It does not store or type passwords or verification codes.
- It does not get around CAPTCHA or bot protection.
- Free weekends do not count as free games, because you do not keep the game.

## Building from source

This part is only for people who want to change the code. You need 64-bit Windows 10 or 11, a processor with AVX2, and Visual Studio Build Tools with C++ and the Windows SDK.

**1. Install LLVM:**

```powershell
winget install --id LLVM.LLVM --exact
```

**2. Download the Blood 0.0.29 installer:**

```powershell
Invoke-WebRequest https://raw.githubusercontent.com/anomalyco/blood/v0.0.29/tools/install/install.ps1 -OutFile install-blood.ps1
```

**3. Read the file, then run it:**

```powershell
powershell -ExecutionPolicy RemoteSigned -File .\install-blood.ps1 -Version 0.0.29
```

**4. Open a new PowerShell window in the project folder.**

**5. Run the tests. They do not use the internet after the first build:**

```powershell
blood test
```

**6. Install Inno Setup, which builds the installer:**

```powershell
winget install --id JRSoftware.InnoSetup --exact
```

**7. Build the app and the installer, which goes to `instalador\saida`:**

```powershell
powershell -ExecutionPolicy Bypass -File .\empacotar.ps1
```

**On Linux,** `empacotar.sh` builds the app and both installers, and `testar.sh` installs the `.deb`, uses the app and takes screenshots. The list of what to install first is in [linux.yml](.github/workflows/linux.yml), which does all of this on GitHub.

**To check the app on Windows,** close DropGoblin and run the command below. It tests the logic, builds the app, opens the real thing and checks when the window appears. It takes a little over a minute. Leave the PC alone meanwhile: some checks are skipped while another window is in use. It opens windows on your screen and queries the stores. With `-Fotos`, it also takes pictures of the window in Portuguese, in `testes\fotos`. With `-Completo`, it checks everything in all five languages, including the wait while another program is full screen, which turns the screen black for a few seconds. Use it before publishing a version.

```powershell
powershell -ExecutionPolicy Bypass -File .\testar.ps1
```

To see the window at another screen scale, run `aplicativo\DropGoblin.exe --scale 150`.

There is also a terminal version, which asks about each offer. It shares the app's memory: what you see there does not become a notification or enter the app's history.

```powershell
blood run terminal.main
```

With `blood run terminal.main -- --all`, it lists everything without touching the memory.

The connection test runs with `blood run`, in the `experimentos\ola_https` folder.

### If something fails

| Message | Cause | Fix |
|---|---|---|
| `failed to inspect native archive` | The command ran in Git Bash, whose `tar` does not open zip files | Use PowerShell |
| `UnknownIssuer` | Windows has not downloaded the site's certificate yet ([issue 13097](https://github.com/anomalyco/blood/issues/13097)) | Open the site once in the browser and try again |
| The program fails to link | `lld-link` is missing or Visual Studio was not found | Check LLVM and use the "x64 Native Tools Command Prompt" |

## Files

The code comments and the two documents below are in Portuguese.

| File | Content |
|---|---|
| [PLANO.md](PLANO.md) | Decisions, risks, architecture and stages |
| [BLOOD.md](BLOOD.md) | What the language is, what it is for and where it still fails |
| [radar](radar) | The logic and the tests. Every sentence the app says is listed in `textos.blood`, with one file per language, such as `textos_es.blood` |
| [terminal](terminal) | The version you open in the terminal |
| [aplicativo](aplicativo) | The window, the icon and the notifications. The window is drawn in `desenho.blood`. `ponte.c` is the only part of the app not written in Blood. The chest sound is computed by `som/bau.py` |
| [instalador](instalador) | The installer script |
| [empacotar.ps1](empacotar.ps1) | Builds the app and the installer |
| [testar.ps1](testar.ps1) | Checks the logic and the running app |
| [aplicativo/linux](aplicativo/linux) | The part that talks to Linux |
| [empacotar.sh](empacotar.sh), [testar.sh](testar.sh) | The same two steps on Linux |
| [experimentos/ola_https](experimentos/ola_https) | The build and HTTPS test |
| [experimentos/janela_tematica](experimentos/janela_tematica) | The first drawing of the window, made before building it |

## Credits

| Who | What they did |
|---|---|
| [Claude](https://claude.com/claude-code), Anthropic's AI | Author of the project: wrote the code, the tests, the text in all five languages and the documentation, and made the drawings and the sound |
| [Bnickbr](https://github.com/Bnickbr) | Had the idea, directed the project, made the decisions, used the app and pointed out what to fix |

The app also relies on the work of these people and companies, who were not directly involved in it:

| Who | How they help |
|---|---|
| [GamerPower](https://www.gamerpower.com) | News about free games |
| [CheapShark](https://www.cheapshark.com) | The lowest price ever seen |
| [Adrenaline](https://www.adrenaline.com.br) | The monthly list of Luna games, the PS Plus games and, if Xbox does not answer, the Game Pass ones |
| [Xbox Wire](https://news.xbox.com) | The Game Pass announcements |
| Epic, Steam, Ubisoft and itch.io | Confirming the offers, and the prices |
| [Blood](https://github.com/anomalyco/blood) | The language the app is written in |
| [Inno Setup](https://jrsoftware.org/isinfo.php) | The Windows installer |
| [GTK](https://www.gtk.org) | The window on Linux |
| [Selawik](https://github.com/microsoft/Selawik), by Microsoft, and [TeX Gyre Pagella](https://www.gust.org.pl/projects/e-foundry/tex-gyre/pagella), by GUST | The fonts on Linux |
| [Impeccable](https://github.com/pbakaus/impeccable) | The guide used for the design review |
| [security-audit-skill](https://github.com/cloudflare/security-audit-skill), by Cloudflare | The guide used for the security review |

## Notice

This is a personal, experimental project, not affiliated with the stores, sites and companies mentioned, or with Anthropic. Blood is pre-alpha and changes almost every day, so the version is pinned to 0.0.28.

## License

[MIT](LICENSE). The two fonts in the Linux installers have their own free licenses, which are included there. The code from other projects that ships inside the app is listed in [THIRD-PARTY-LICENSES.txt](THIRD-PARTY-LICENSES.txt).
