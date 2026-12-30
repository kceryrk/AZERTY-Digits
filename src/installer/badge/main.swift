// AZERTY Digits badge helper: an input method that exists only to show a full-size menu bar badge.
// Third-party keyboard layouts get a 16x16 pt icon box; input methods may use Apple's 22x16 pt.
// Typing still comes from the installed AZERTY Digits layout.
import Cocoa
import Carbon
import InputMethodKit
let layoutID = "org.unknown.keylayout.AZERTYDigits"
let layoutData: Data? = {
  let f = [kTISPropertyInputSourceID as String: layoutID] as CFDictionary
  guard let l = TISCreateInputSourceList(f, true)?.takeRetainedValue() as? [TISInputSource] else { return nil }
  for s in l { if let p = TISGetInputSourceProperty(s, kTISPropertyUnicodeKeyLayoutData) { return Unmanaged<CFData>.fromOpaque(p).takeUnretainedValue() as Data } }
  return nil
}()
func translate(_ key: UInt16, _ mods: UInt32, _ state: inout UInt32) -> String? {
  guard let data = layoutData else { return nil }
  var n = 0, buf = [UniChar](repeating: 0, count: 8)
  let err = data.withUnsafeBytes { UCKeyTranslate($0.bindMemory(to: UCKeyboardLayout.self).baseAddress!, key, UInt16(kUCKeyActionDown), mods, UInt32(LMGetKbdType()), 0, &state, 8, &n, &buf) }
  return err == noErr ? String(utf16CodeUnits: buf, count: n) : nil
}
let anywhere = NSRange(location: NSNotFound, length: NSNotFound)
/// Only accents (dead keys) are handled here; every other key passes through untouched.
/// A waiting accent is shown as marked text, so each app underlines it like it does for macOS layouts.
@objc(BadgeController) class BadgeController: IMKInputController {
  var dead: UInt32 = 0, accent = ""
  func wait(_ state: UInt32, _ c: IMKTextInput) {
    var s = state; accent = translate(UInt16(kVK_Space), 0, &s) ?? ""; dead = state
    c.setMarkedText(NSAttributedString(string: accent), selectionRange: NSRange(location: accent.utf16.count, length: 0), replacementRange: anywhere)
  }
  func finish(_ c: IMKTextInput?) { guard dead != 0 else { return }; dead = 0; c?.insertText(accent, replacementRange: anywhere) }
  override func activateServer(_ sender: Any!) {
    super.activateServer(sender); dead = 0
    (sender as? IMKTextInput)?.overrideKeyboard(withKeyboardNamed: layoutID)
  }
  override func commitComposition(_ sender: Any!) { finish(sender as? IMKTextInput) }
  override func deactivateServer(_ sender: Any!) { finish(sender as? IMKTextInput); super.deactivateServer(sender) }
  override func recognizedEvents(_ sender: Any!) -> Int { Int(NSEvent.EventTypeMask.keyDown.rawValue) }
  override func handle(_ event: NSEvent!, client sender: Any!) -> Bool {
    guard let e = event, e.type == .keyDown, let c = sender as? IMKTextInput else { return false }
    if !e.modifierFlags.isDisjoint(with: [.command, .control]) { finish(c); return false }
    var mods: UInt32 = 0
    if e.modifierFlags.contains(.shift) { mods |= UInt32(shiftKey >> 8) }
    if e.modifierFlags.contains(.option) { mods |= UInt32(optionKey >> 8) }
    if e.modifierFlags.contains(.capsLock) { mods |= UInt32(alphaLock >> 8) }
    var fresh: UInt32 = 0; _ = translate(e.keyCode, mods, &fresh)   // is this key itself an accent?
    if dead == 0 { if fresh != 0 { wait(fresh, c); return true }; return false }
    if Int(e.keyCode) == kVK_Delete { dead = 0; c.setMarkedText("", selectionRange: NSRange(location: 0, length: 0), replacementRange: anywhere); return true }
    var state = dead
    guard let s = translate(e.keyCode, mods, &state), !s.isEmpty,
          !s.unicodeScalars.contains(where: { $0.value < 32 || $0.value == 127 || (0xF700...0xF8FF).contains($0.value) }) else { finish(c); return false }
    dead = 0; c.insertText(s, replacementRange: anywhere)
    if fresh != 0 { wait(fresh, c) }
    return true
  }
}
let server = IMKServer(name: Bundle.main.infoDictionary!["InputMethodConnectionName"] as? String, bundleIdentifier: Bundle.main.bundleIdentifier)
NSApplication.shared.run()
