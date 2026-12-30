# AZERTY-Digits

<p align="center">
  <a href="https://github.com/kceryrk/AZERTY-Digits/releases/latest">
    <img src="https://img.shields.io/badge/Download-macOS%20%26%20Windows-007AFF?style=for-the-badge&logo=apple&logoColor=white" alt="Download Latest Release" />
  </a>
  <a href="https://ko-fi.com/kaecr">
    <img src="https://img.shields.io/badge/Support%20on-Ko--fi-FF5E5B?style=for-the-badge&logo=kofi&logoColor=white" alt="Support on Ko-fi" />
  </a>
  <img src="https://img.shields.io/github/v/release/kceryrk/AZERTY-Digits?style=for-the-badge&color=34C759" alt="Release Version" />
</p>

<p align="center">
  <b>Direct access to digits on macOS &amp; Windows AZERTY keyboards — without holding Shift.</b><br>
  <i>Accès direct aux chiffres sur clavier AZERTY pour macOS et Windows — sans maintenir la touche Majuscule.</i>
</p>

<p align="center">
  <a href="#english">English</a> • <a href="#français">Français</a> • <a href="#screenshots--preview">Screenshots & Preview</a> • <a href="#installation-macos">macOS</a> • <a href="#installation-windows">Windows</a>
</p>

---

## Screenshots & Preview

<p align="center">
  <img src="media/installer-preview.png" alt="AZERTY Digits Installer in dark mode" width="400" />
  &nbsp;&nbsp;
  <img src="media/installer-light.png" alt="AZERTY Digits Installer in light mode, in French" width="400" /><br>
  <em><b>AZERTY Digits Installer:</b> live keyboard and menu bar previews, in dark and light mode, in English and French.</em>
</p>

<br>

<p align="center">
  <img src="media/badge-designs.png" alt="The 11 Apple-size badges, hollow and filled" width="680" /><br>
  <em><b>Apple-size badges:</b> 11 designs, hollow or filled.</em>
</p>

<br>

<p align="center">
  <img src="media/menubar-badge-preview.png" alt="FR12 badge in the macOS menu bar" width="300" /><br>
  <em><b>In the menu bar:</b> the FR12 badge, as large as Apple's own.</em>
</p>

<br>

<p align="center">
  <img src="media/custom-layout-converter.png" alt="Other Layout window" width="400" /><br>
  <em><b>Other layouts:</b> convert any macOS keyboard layout to direct digits.</em>
</p>

<br>

<p align="center">
  <img src="media/macos-shortcuts-number-keys.png" alt="macOS System Shortcuts with Numbers" width="620" /><br>
  <em><b>Intuitive Shortcuts:</b> macOS system shortcuts (e.g. Screenshot <code>Cmd+Shift+3</code>, <code>Cmd+Shift+4</code>) display the actual digits directly (<code>3</code>, <code>4</code>) instead of symbols (<code>"</code>, <code>'</code>), making system key combinations far more intuitive and easier to remember.</em>
</p>

---

<a name="english"></a>
## English

**AZERTY-Digits** provides native **macOS** and **Windows** keyboard layouts with **direct access to numbers** on the top row without holding `Shift` or `Caps Lock`. Designed especially for developers, accountants, students, and laptop users who type numbers frequently without a numeric keypad.

### ✨ Features
- **Direct Numbers without Shift**: Type `1 2 3 4 5 6 7 8 9 0` directly. Hold `Shift` for symbols (`& é " ' ( - è _ ç à` on French PC, `& é " ' ( § è ! ç à` on Belgian PC).
- **Regional Variants**:
  - **macOS**: France (FR), Belgium (BE), Luxembourg (LU), Morocco (MA), Algeria (DZ), and French PC (FRPC).
  - **Windows 10 / 11 (x64, WOW64 & ARM64)**: French PC AZERTY (`040c`) and Belgian PC AZERTY (`080c`), with optional `°`, `+`, and `_` swaps.
- **Native GUI Installers**: Live interactive keyboard preview, FR/EN language toggle, Dark & Light mode support, one-click install/update/uninstall, and update popup with What's New. Requires macOS 14+ (Apple silicon or Intel) or Windows 10/11 (x64 / ARM64).
- **Lock Screen & Login Support**: Works natively on the macOS Login Window (`/Library`) and Windows Lock / Welcome Screen (`.DEFAULT`) to type PINs and passwords without Shift.
- **Adaptive Menu Bar Icons & Optional Apple-Size Badge (macOS)**: Native pill badges matching macOS Dark/Light modes, plus an optional helper displaying a full 22×16 pt badge in 11 hollow/filled designs (off by default, ~7.5 MB idle).
- **Zero Background Resource Usage**: Installs a standard OS-native layout (`.keylayout` on macOS, `kbd*.dll` on Windows) — zero background process, zero CPU or battery drain (without the optional macOS badge helper).

---

<a name="français"></a>
## Français

**AZERTY-Digits** fournit des dispositions de clavier natives pour **macOS** et **Windows** permettant un **accès direct aux chiffres** sur la rangée supérieure, sans maintenir `Shift` ni `Verr. Maj`. Indispensable pour les développeurs, comptables, étudiants et utilisateurs d'ordinateurs portables sans pavé numérique.

### ✨ Fonctionnalités
- **Chiffres directs sans Majuscule** : Tapez directement `1 2 3 4 5 6 7 8 9 0`. Maintenez `Shift` pour les caractères accentués et symboles (`& é " ' ( - è _ ç à` en Français PC, `& é " ' ( § è ! ç à` en Belge PC).
- **Variantes régionales** :
  - **macOS** : France (FR), Belgique (BE), Luxembourg (LU), Maroc (MA), Algérie (DZ) et Français PC (FRPC).
  - **Windows 10 / 11 (x64, WOW64 & ARM64)** : Français PC AZERTY (`040c`) et Belge PC AZERTY (`080c`), avec options `°`, `+` et `_`.
- **Installateurs Graphiques Natifs** : Aperçu interactif du clavier en direct, bascule FR/EN, thème clair/sombre, installation/mise à jour/désinstallation en un clic et fenêtre de mise à jour avec nouveautés. Nécessite macOS 14+ (Apple silicon ou Intel) ou Windows 10/11 (x64 / ARM64).
- **Compatible Écran de Verrouillage & Ouverture de Session** : Saisissez votre mot de passe ou code PIN sans Shift dès le démarrage sur macOS (`/Library`) et Windows (`.DEFAULT`).
- **Icônes Barre des Menus & Badge Taille Apple (macOS)** : Badges natifs adaptés au mode sombre/clair, plus un assistant facultatif affichant un vrai badge de 22×16 pt en contour ou plein (11 modèles, désactivé par défaut, ~7,5 Mo au repos).
- **100% Natif et Léger** : Utilise les formats natifs du système (`.keylayout` sur macOS, `kbd*.dll` sur Windows) — aucun processus en arrière-plan, aucune consommation de batterie ou de mémoire (sans l'assistant de badge facultatif sur macOS).

---

<a name="installation-macos"></a>
## Installation — macOS

### Option 1 : Application Graphique (Recommandé)
1. Téléchargez la dernière version : [**Télécharger AZERTY Digits (DMG)**](https://github.com/kceryrk/AZERTY-Digits/releases/latest).
2. Ouvrez le `.dmg` et lancez **AZERTY Digits Installer.app**.
   Si macOS bloque l'ouverture (l'app n'est pas notariée par Apple) : **Réglages Système** > **Confidentialité et sécurité** > **Ouvrir quand même**.
3. Choisissez votre disposition et votre icône, puis cliquez sur **Installer**.
4. Activez la disposition dans :
   **Réglages Système** > **Clavier** > **Méthodes de saisie** > **Modifier...** > **+** > **Autres** > **AZERTY Digits**.
   Avec un badge « Taille Apple », ajoutez aussi **+** > **Français** > **AZERTY Digits (badge)**, puis cliquez sur **Autoriser**.

### Option 2 : Terminal / Script Shell
```bash
./src/install.sh install              # Installer pour l'utilisateur actuel (~/Library/Keyboard Layouts)
./src/install.sh install --all-users  # Installer pour tous les utilisateurs / Écran de verrouillage (/Library)
./src/install.sh update               # Mettre à jour la disposition
./src/install.sh uninstall            # Désinstaller
./src/install.sh status               # Vérifier l'état de l'installation
```

> [!NOTE]
> Après l'installation sur macOS, fermez votre session ou redémarrez votre Mac si le système n'affiche pas immédiatement la disposition dans la liste des méthodes de saisie.

---

<a name="installation-windows"></a>
## Installation — Windows (10 / 11)

### Option 1 : Installateur Graphique Autonome (Recommandé)
1. Téléchargez **`AZERTY-Digits-Installer.exe`** (x64 ou ARM64) depuis la [**dernière release**](https://github.com/kceryrk/AZERTY-Digits/releases/latest).
2. Lancez `AZERTY-Digits-Installer.exe` — aucune dépendance externe (.NET ou runtime) requise.
3. Choisissez **Français – PC** ou **Belge – PC**, cochez vos options (`°`, `_`, écran de verrouillage), puis cliquez sur **Installer** (élévation UAC automatique).
4. Appuyez sur **`Win + Espace`** pour basculer immédiatement vers **AZERTY Digits**.

### Option 2 : PowerShell CLI (Administrateur)
Depuis l'archive `AZERTY-Digits-Windows-x64.zip` (ou après compilation) :
```powershell
.\src\windows\install.ps1 install -Variant FR -LockScreen              # Français PC + Écran de verrouillage
.\src\windows\install.ps1 install -Variant BE -Degree -LockScreen      # Belge PC + option ° + Écran de verrouillage
.\src\windows\install.ps1 update  -Variant FR -Degree                  # Mettre à jour
.\src\windows\install.ps1 status                                       # Vérifier l'état
.\src\windows\install.ps1 uninstall                                    # Désinstaller proprement
```

### Option 3 : Compiler depuis les sources (Windows / Linux)
- **Sur Windows (Visual Studio / MSVC — x64, WOW64 & ARM64)** :
  ```powershell
  .\src\windows\build.ps1 -Arch all
  ```
- **Sur Linux / macOS (cross-compilation MinGW-w64 — x64 & WOW64)** :
  ```bash
  ./src/windows/build.sh
  python3 src/windows/verify_build.py
  ```
- Des fichiers sources **`.klc`** compatibles Microsoft Keyboard Layout Creator sont également disponibles dans [`src/windows/layouts/`](src/windows/layouts/).

---

## SEO & Keywords / Mots-clés
`macos azerty direct digits` • `windows azerty direct digits` • `clavier azerty chiffres sans shift` • `french azerty numbers without shift` • `belgian azerty numbers without shift` • `clavier azerty windows chiffres directs` • `windows keyboard layout direct numbers` • `chiffres accès direct azerty`
