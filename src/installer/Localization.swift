import Cocoa

enum AppLanguage: String {
    case en = "en"
    case fr = "fr"
    
    var toggleTitle: String {
        switch self {
        case .en: return "🇫🇷 Français"
        case .fr: return "🇬🇧 English"
        }
    }
}

final class L10n {
    static var current: AppLanguage {
        get {
            let saved = UserDefaults.standard.string(forKey: "appLanguage")
            if let saved = saved, let lang = AppLanguage(rawValue: saved) {
                return lang
            }
            let preferred = Locale.preferredLanguages.first ?? "en"
            return preferred.hasPrefix("fr") ? .fr : .en
        }
        set {
            UserDefaults.standard.set(newValue.rawValue, forKey: "appLanguage")
        }
    }

    static var isFR: Bool { current == .fr }

    // MARK: - Localized Strings

    static var windowTitle: String {
        isFR ? "Installateur AZERTY Digits" : "AZERTY Digits Installer"
    }

    static var subtitle: String {
        isFR
            ? "Chiffres accessibles directement sur la rangée supérieure sans Shift ni Verrouillage Majuscule. Touches Option, Option+Shift et le reste de la disposition Apple restent inchangés."
            : "Digits on the number row without Shift or Caps Lock. Option, Option+Shift and the rest of Apple's French layout are unchanged."
    }

    static var menuBarIconLabel: String {
        isFR ? "Icône barre des menus" : "Menu Bar Icon"
    }

    static var menuBarIconSubtitle: String {
        isFR ? "Choisissez le badge affiché dans la barre des menus de macOS." : "Choose the badge shown in your macOS menu bar."
    }

    static var alwaysDarkIcon: String {
        isFR ? "Toujours utiliser l'icône sombre (badge noir)" : "Always use dark icon (black badge)"
    }

    static var badgeKindStandard: String { "Standard" }
    static var badgeKindApple: String { isFR ? "Taille Apple" : "Apple size" }

    static var layoutTitle: String { isFR ? "Disposition du clavier" : "Keyboard Layout" }

    static var darkIconTitle: String { isFR ? "Toujours en noir" : "Always black" }
    static var darkIconCaption: String {
        isFR ? "Sinon, blanc en mode sombre et noir en mode clair." : "Otherwise white in dark mode and black in light mode."
    }

    static var allUsersTitle: String { isFR ? "Écran verrouillé et tous les comptes" : "Lock screen and all users" }
    static var allUsersCaption: String {
        isFR ? "Pour taper vos mots de passe avec les chiffres directs. Demande un mot de passe administrateur." : "Type passwords with direct digits too. Needs an administrator password."
    }

    static var underscoreTitle: String { isFR ? "_ sans Shift" : "_ without Shift" }
    static var underscoreCaption: String {
        isFR ? "La touche après ° tape _ au lieu de -." : "The key after ° types _ instead of -."
    }

    static var degreeTitle: String { isFR ? "° sans Shift" : "° without Shift" }
    static var degreeCaption: String {
        isFR ? "La touche après 0 tape °, et ) avec Shift, comme (." : "The key after 0 types °, and ) with Shift, like (."
    }

    static var updateChecking: String { isFR ? "Recherche de mises à jour…" : "Checking for updates…" }
    static var updateNone: String { isFR ? "À jour" : "Up to date" }
    static var updateCheckFailed: String { isFR ? "Impossible de rechercher les mises à jour." : "Could not check for updates." }
    static func updateAvailable(_ tag: String) -> String { isFR ? "Nouvelle version : \(tag)" : "New version: \(tag)" }

    static var exporterTitle: String { isFR ? "Autre disposition" : "Other Layout" }
    static var exporterSubtitle: String {
        isFR ? "Convertissez une autre disposition macOS pour avoir les chiffres sans Shift." : "Convert another macOS keyboard layout so the number row types digits without Shift."
    }
    static var exporterSources: [String] {
        isFR
            ? ["Français – PC", "Français – Apple", "Disposition active", "Fichier .keylayout…"]
            : ["French – PC", "French – Apple", "Current active layout", ".keylayout file…"]
    }
    static var exporterSourceLabel: String { isFR ? "Disposition source" : "Source layout" }
    static var exporterNameLabel: String { isFR ? "Nouveau nom" : "New name" }
    static var exporterNoFile: String { isFR ? "Aucun fichier choisi." : "No file selected." }
    static var exporterBrowse: String { isFR ? "Parcourir…" : "Browse…" }
    static var exporterInfo: String {
        isFR ? "Les symboles d'origine (& é \" ' ( - è _ ç à) restent accessibles avec Shift." : "The original symbols (& é \" ' ( - è _ ç à) stay available with Shift."
    }
    static var exporterSave: String { isFR ? "Enregistrer…" : "Save File…" }
    static var exporterOpenUkelele: String { isFR ? "Ouvrir dans Ukelele" : "Open in Ukelele" }
    static var exporterClose: String { isFR ? "Fermer" : "Close" }

    // Toasts: a few words each
    static var toastInstalled: String { isFR ? "AZERTY Digits installé" : "AZERTY Digits installed" }
    static var toastUpdated: String { isFR ? "AZERTY Digits mis à jour" : "AZERTY Digits updated" }
    static var toastBadgeInstalled: String { isFR ? "Badge installé" : "Badge installed" }
    static var toastBadgeRemoved: String { isFR ? "Badge supprimé" : "Badge removed" }
    static var toastBadgeFailed: String { isFR ? "Badge non modifié" : "Badge not changed" }
    static var toastLogOut: String { isFR ? "Reconnectez-vous pour l'ajouter" : "Log out and back in to add it" }
    static var toastLogOutButton: String { isFR ? "Fermer la session" : "Log Out" }
    static var toastLogOutManually: String { isFR ? "Utilisez menu Pomme > Fermer la session" : "Use Apple menu > Log Out" }
    static var toastRemoved: String { isFR ? "AZERTY Digits désinstallé" : "AZERTY Digits removed" }
    static var toastRemovedHint: String { isFR ? "Retirez-le aussi des Méthodes de saisie" : "Remove it from Input Sources too" }
    static var toastOpenSettings: String { isFR ? "Réglages" : "Settings" }
    static var toastCancelled: String { isFR ? "Annulé" : "Cancelled" }
    static var toastNothingChanged: String { isFR ? "Rien n'a changé" : "Nothing was changed" }
    static var toastFailed: String { isFR ? "Échec" : "Something went wrong" }
    static var toastLayoutMissing: String { isFR ? "Fichier de disposition absent de l'app" : "Layout file missing from the app" }
    static var statusIconSaved: String { isFR ? "Préférence d'icône enregistrée." : "Icon preference saved." }
    static var nextStepsBadge: String {
        isFR
            ? "Après l'installation, fermez la session, ajoutez « AZERTY Digits (badge) » dans Réglages Clavier > + > Français, puis Autoriser."
            : "After installing, log out and back in, add \"AZERTY Digits (badge)\" in Keyboard Settings > Input Sources > + > French, then click Allow."
    }

    // Updates
    static func updatePromptTitle(_ tag: String) -> String {
        let version = tag.hasPrefix("v") ? String(tag.dropFirst()) : tag
        return isFR ? "AZERTY Digits \(version) est disponible" : "AZERTY Digits \(version) is available"
    }
    static func updatePromptText(current: String) -> String {
        isFR
            ? "Vous avez la version \(current). L'app se met à jour puis se rouvre. Votre disposition reste installée."
            : "You have version \(current). The app updates, then opens again. Your keyboard layout stays installed."
    }
    static var installUpdate: String { isFR ? "Installer la mise à jour" : "Install Update" }
    static var updateWhatsNew: String { isFR ? "Nouveautés" : "What's New" }
    static var updateNewTag: String { isFR ? "Nouveau" : "New" }
    static var updateLater: String { isFR ? "Plus tard" : "Later" }
    static func notesNewer(current: String) -> String {
        isFR ? "Nouveautés depuis votre version (\(current)) :" : "What's new since your version (\(current)):"
    }
    static func notesUpToDate(current: String) -> String {
        isFR ? "Vous avez la dernière version (\(current))." : "You have the latest version (\(current))."
    }
    static var updatingTitle: String { isFR ? "Mise à jour d'AZERTY Digits" : "Updating AZERTY Digits" }
    static func updatingDownload(_ tag: String) -> String { isFR ? "Téléchargement de \(tag)…" : "Downloading \(tag)…" }
    static var updatingConnect: String { isFR ? "Connexion à GitHub…" : "Connecting to GitHub…" }
    static var updatingProgress: String { isFR ? "%.1f Mo sur %.1f Mo" : "%.1f MB of %.1f MB" }
    static var updatingInstall: String { isFR ? "Installation de la nouvelle version…" : "Installing the new version…" }
    static var updatingRelaunch: String { isFR ? "Réouverture…" : "Opening it again…" }
    static var updatingCancel: String { isFR ? "Annuler" : "Cancel" }

    static func pillInstalled(ver: String) -> String { isFR ? "v\(ver) · Installé" : "v\(ver) · Installed" }
    static var pillNotInstalled: String { isFR ? "Non installé" : "Not installed" }

    static var badgeHollow: String { isFR ? "Contour" : "Hollow" }
    static var badgeFilled: String { isFR ? "Plein" : "Filled" }

    static var badgeHelp: String {
        isFR
            ? "Ajoute « AZERTY Digits (badge) », une méthode de saisie avec un badge aussi grand que ceux d'Apple, qui tape avec votre disposition AZERTY Digits. Gardez aussi AZERTY Digits : macOS l'utilise pour les mots de passe et l'écran de verrouillage."
            : "Adds \"AZERTY Digits (badge)\", an input method with a badge as large as Apple's that types with your AZERTY Digits layout. Keep AZERTY Digits too: macOS uses it for passwords and the lock screen."
    }

    static func badgeSubtitle(file: String) -> String {
        switch file {
        case "app": return "Original"
        case "az12": return isFR ? "AZERTY Digits, deux tons" : "AZERTY Digits, two-tone"
        case "fr12": return isFR ? "France, deux tons" : "France, two-tone"
        case "fr": return "France"
        case "be": return isFR ? "Belgique" : "Belgium"
        case "lu": return "Luxembourg"
        case "ma": return isFR ? "Maroc" : "Morocco"
        case "dz": return isFR ? "Algérie" : "Algeria"
        default: return iconSubtitleForStyle(file: file)
        }
    }

    static var statusBadgeChanged: String {
        isFR
            ? "Cliquez sur Installer ou Mettre à jour pour appliquer le badge."
            : "Click Install or Update to apply the badge."
    }

    static var otherLayout: String {
        isFR ? "Autre disposition..." : "Other Layout..."
    }

    static var previewLegend: String {
        isFR
            ? "Les touches en surbrillance tapent les chiffres par défaut sans Shift. Maintenez Shift pour les symboles standards."
            : "Highlighted keys type digits by default without Shift. Hold Shift to access standard symbols."
    }

    static var allUsersHelp: String {
        isFR
            ? "Requis pour saisir des chiffres sans Shift sur l'écran de verrouillage et à l'ouverture de session (codes PIN, mots de passe). S'installe dans /Library/Keyboard Layouts/ avec privilèges administrateur."
            : "Required if you want this layout to be used on the lock screen and login window (e.g. typing digits in password or PIN codes without Shift). Installs to /Library/Keyboard Layouts/ with administrator privileges."
    }

    static var underscoreHelp: String {
        isFR
            ? "Désactivé : touche 24 tape - sans Shift et _ avec Shift.\nActivé : touche 24 tape _ sans Shift, et Shift donne toujours _."
            : "Off: key 24 types - without Shift and _ with Shift.\nOn: key 24 types _ without Shift, and Shift still gives _."
    }

    static var degreeHelp: String {
        isFR
            ? "Désactivé : touche 27 tape ) sans Shift et ° avec Shift.\nActivé : touche 27 tape ° sans Shift et ) avec Shift, afin que ( et ) soient au même niveau Shift."
            : "Off: key 27 types ) without Shift and ° with Shift, so ( and ) end up on different Shift levels.\nOn: key 27 types ° without Shift and ) with Shift, so ( and ) share the Shift level."
    }

    static var optionsTitle: String {
        isFR ? "Options de la disposition" : "Layout Options"
    }

    static var installButton: String {
        isFR ? "Installer" : "Install"
    }

    static var updateButton: String {
        isFR ? "Mettre à jour" : "Update"
    }

    static var uninstallButton: String {
        isFR ? "Désinstaller" : "Uninstall"
    }

    static var keyboardSettingsButton: String {
        isFR ? "Ouvrir Réglages Clavier" : "Open Keyboard Settings"
    }

    static var checkUpdatesButton: String {
        isFR ? "Rechercher des mises à jour" : "Check for Updates"
    }

    static var supportButton: String {
        isFR ? "☕ Soutenir sur Ko-fi" : "☕ Support on Ko-fi"
    }

    static var nextStepsNote: String {
        isFR
            ? "Après l'installation, fermez la session, puis ajoutez AZERTY Digits dans Réglages Clavier > Méthodes de saisie > + > Autres."
            : "After installing, log out and back in, then add AZERTY Digits in Keyboard Settings > Input Sources > + > Others."
    }

    static var releaseNotesButton: String {
        isFR ? "Notes de version" : "Release Notes"
    }

    static var updateNowButton: String {
        isFR ? "Mettre à jour maintenant" : "Update Now"
    }

    static func iconSubtitleForStyle(file: String) -> String {
        switch file {
        case "fr": return isFR ? "France (2 lettres)" : "France (2 letters)"
        case "be": return isFR ? "Belgique (2 lettres)" : "Belgium (2 letters)"
        case "f":  return isFR ? "France (1 lettre)" : "France (1 letter)"
        case "b":  return isFR ? "Belgique (1 lettre)" : "Belgium (1 letter)"
        case "app": return isFR ? "Icône AZERTY Digits" : "AZERTY Digits App Icon"
        case "lu": return isFR ? "Luxembourg (2 lettres)" : "Luxembourg (2 letters)"
        case "l":  return isFR ? "Luxembourg (1 lettre)" : "Luxembourg (1 letter)"
        case "ma": return isFR ? "Maroc (2 lettres)" : "Morocco (2 letters)"
        case "m":  return isFR ? "Maroc (1 lettre)" : "Morocco (1 letter)"
        case "dz": return isFR ? "Algérie (2 lettres)" : "Algeria (2 letters)"
        case "d":  return isFR ? "Algérie (1 lettre)" : "Algeria (1 letter)"
        case "dg": return isFR ? "Chiffres (DG)" : "Digits"
        case "123": return isFR ? "Numérique (123)" : "Numeric"
        case "frpc": return isFR ? "Français PC" : "French PC"
        default: return ""
        }
    }
}

extension L10n {
    static var statusInstalledSystem: String {
        isFR
            ? "Installé pour tous, y compris l'écran de verrouillage."
            : "Installed for all users, including the lock screen."
    }

    static var statusInstalledUser: String {
        isFR
            ? "Installé pour votre compte uniquement."
            : "Installed for your account only."
    }

    static var statusNotInstalled: String {
        isFR
            ? "Choisissez votre disposition, puis cliquez sur Installer."
            : "Choose your layout, then click Install."
    }

    static func statusSelectedLayout(name: String) -> String {
        isFR
            ? "Disposition sélectionnée : \(name). Cliquez sur Installer ou Mettre à jour."
            : "Selected layout: \(name). Click Install/Update to apply."
    }

    static var statusInstallAllSelected: String {
        isFR
            ? "Installation pour tous les utilisateurs sélectionnée. Cliquez sur Installer ou Mettre à jour (mot de passe administrateur requis)."
            : "Install for all users selected. Click Install or Update (requires admin password)."
    }

    static var statusInstallUserSelected: String {
        isFR
            ? "Installation pour l'utilisateur actuel sélectionnée. Cliquez sur Installer ou Mettre à jour."
            : "Install for current user selected. Click Install or Update."
    }

    static var statusClickUpdateToApply: String {
        isFR
            ? "Cliquez sur Mettre à jour pour appliquer les nouveaux symboles."
            : "Click Update to apply the new symbols."
    }

    static var statusAlreadyInstalled: String {
        isFR
            ? "Déjà installé"
            : "Already installed"
    }

    static var statusNothingToRemove: String {
        isFR ? "Rien à désinstaller" : "Nothing to remove"
    }
}
