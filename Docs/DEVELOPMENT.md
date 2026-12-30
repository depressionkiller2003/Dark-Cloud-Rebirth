# Development

Use a short feature branch and open a pull request against main. Include the affected scene, test results and any save compatibility changes.

## Source checks

Run the following from the repository root with a C++17 compiler.

    g++ -std=c++17 -I"DarkCloudRebirth UE File/Source/DarkCloudRebirth" Tests/Menu.cpp -o menu-test
    ./menu-test
    g++ -std=c++17 -I"DarkCloudRebirth UE File/Source/DarkCloudRebirth" Tests/PlayStation.cpp -o pad-test
    ./pad-test

## Unreal workstation

1. Use Unreal Engine 5.8 with Windows C++ build tools. Restore the matching private Content and Build folders from the development workspace before opening the project. Keep those files backed up separately.
2. On a fresh checkout, copy Config/DefaultEngine.example.ini to Config/DefaultEngine.ini inside the project. Keep existing local settings on an established workstation.
3. Generate project files from DarkCloudRebirth.uproject and build DarkCloudRebirthEditor for Development Editor on Win64. Open the title map and test New Game, naming, save/load and the full cinematic.
4. Stage a Windows Shipping build separately. Verify the launcher, dialogue, saves and standalone scene before replacing Distribution/Latest Game/Windows. Refresh the tester ZIP and its checksum when releasing.

The launcher and dialogue editor depend on local Windows resources. Mainland scripts depend on local reference art, Blender or Node tooling. The GitHub source archive excludes the runtime, generated media, private configuration and raw logs.

## Next milestone

Test the empty Norune valley and its approaches on the 8 km mainland. Validate map alignment and one movable building across two saves before expanding Georama. Keep the cinematic level separate.
