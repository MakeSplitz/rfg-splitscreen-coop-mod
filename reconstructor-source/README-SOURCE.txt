Source of the Reconstructor build shipped with the Red Faction Guerrilla splitscreen co-op mod
(Launcher.exe, Host.dll, Reconstructor.dll, DevTools.dll), under the Mozilla Public License 2.0 (License.txt).
Based on https://github.com/rfg-modding/Reconstructor with changes for a second local player
(player update, camera and render callbacks) and an rfg.exe version check in the launcher.
The co-op plugin (CoopTools.dll) is a separate work and is not included.

To build it, get these dependencies at these commits, in the folders named here:
  Dependencies/IconFontCppHeaders  https://github.com/juliettef/IconFontCppHeaders.git  8cac2b5d9cfc566d3fa90bf6820a95e3c5ed5478
  Dependencies/RFGR_Types  https://github.com/rfg-modding/RFGR_Types.git  cbafa9ad5a884fc7dc8fb792eca18e8e682230e4
  Dependencies/RSL2-Dependencies  https://github.com/rfg-modding/RSL2-Dependencies.git  bdbaf1c135dbc98619f35cfdc76a6754ee530df1
  Dependencies/asmjit  https://github.com/asmjit/asmjit.git  e13642567393a4bfc8c5607b33337b2ed3b0d01e
  Dependencies/imgui  https://github.com/ocornut/imgui.git  3ea0fad204e994d669f79ed29dcaf61cd5cb571d
  Dependencies/kiero  https://github.com/rfg-modding/kiero.git  9197ab0045190701980c8def41a58906c85f1074
  Dependencies/pugixml  https://github.com/zeux/pugixml.git  db78afc2b7d8f043b4bc6b185635d949ea2ed2a8
  Dependencies/sentry-native  https://github.com/getsentry/sentry-native.git  d4f8268495169f23ec46e0a0218cb2d4fde5d461
  Dependencies/sol2  https://github.com/ThePhD/sol2.git  bb5f60e138191bb5838ffbd9d458701ff3b05552
  Dependencies/subhook  https://github.com/rfg-modding/subhook.git  ded3ee67263347e1a731f0149b74658acee65d3c
  Dependencies/tracy  https://github.com/wolfpld/tracy.git  da29ec975b674682d41ad5d439cf15ed908f72a6
