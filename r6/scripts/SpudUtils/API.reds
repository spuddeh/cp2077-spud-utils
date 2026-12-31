// ======================================================================================
// Mod Name: SpudUtils
// Author: Spuddeh
// Description: The library itself: which version is installed.
// Mod Version: 0.2.0
// Credits: none
// ======================================================================================

module SpudUtils

native func SpudUtils_Version() -> String;
native func SpudUtils_AtLeast(major: Int32, minor: Int32, patch: Int32) -> Bool;

public abstract class API {
  /// The installed version, such as "0.2.0".
  public static func Version() -> String {
    return SpudUtils_Version();
  }

  /// True when the installed version is this one or newer.
  public static func AtLeast(major: Int32, minor: Int32, patch: Int32) -> Bool {
    return SpudUtils_AtLeast(major, minor, patch);
  }
}
