# Breeze for EZ-FLASH Air

**Breeze 0.7 / T7** targets Air FW5. Emulator checks passed. Physical testing is pending.

See the [version history and changelog](CHANGELOG.md) for custom kernel changes since the official Air 1.06 baseline.

[Download T7 prerelease](https://github.com/AmosAnderson/breeze-ezflash/releases/download/v0.7/Breeze-0.7-T7.zip) | [Changes and test plan](release/Breeze-0.7-T7/RELEASE.md) | [Setup and rollback](release/Breeze-0.7-T7/INSTALL.txt) | [T6.2 backup](https://github.com/AmosAnderson/breeze-ezflash/releases/download/v0.6.2/Breeze-0.6.2-T6.2.zip)

On [GitHub Releases](https://github.com/AmosAnderson/breeze-ezflash/releases), choose the attached Breeze ZIP for your version. The source archives omit the packaged kernel.

Use the [Breeze build and test instructions](preview/README.md) for this version.
The original vendor instructions below omit the Breeze artwork.

![Lagoon, Mint and Sunrise in the T7 preview](preview/Accents-T7.png)

## Original EZ-FLASH Air kernel notes

### How to build 

    1.We use devkitARM_r53, you can use the current version or newer.
    2.Set the following environment variables in system, or modify the value in build.bat, based on your installation path
 
        PATH,DEVKITARM,DEVKITPRO,LIBGBA

    3.Double click on build.bat under winodws. If it goes well, you will get ezairkernel.gba
    4.Double click on  Link_kernel_image.exe link the ezairkernel.gba and image.bin to ezairkernel.bin, that is the Air kernel upgrade file
