## Credits
* **PistonMiner** for their work on the TTYD scripting disassembly, the initial code for the rel framework, and the elf2rel, gcipack, and rellink utilities. (GitHub repo for these tools [here](https://github.com/PistonMiner/ttyd-tools).)
* **Jdaster64** for their work on various projects, such as the [Shufflizer](https://github.com/jdaster64/shufflizer) and the [Tower of Trials](https://github.com/jdaster64/ttyd-tot).

## Overview
This is a project that I have made for the GameCube version of Paper Mario: The Thousand-Year Door. It is the equivalent of a practice rom, but is loaded from the memory card rather than being applied to an iso.

Note that this specific readme is for the **Arbitrary Script Execution (ASE)** build of the project. If you are looking for the readme for the standard build, it can be found [here](https://github.com/Zephiles/TTYD-Practice-Codes/blob/master/README.md).

## Download
The latest **Arbitrary Script Execution (ASE)** release can be found on the [releases page](https://github.com/Zephiles/TTYD-Practice-Codes/releases).

## Usage
See the [user manual](https://github.com/Zephiles/TTYD-Practice-Codes/blob/ASE/USER_MANUAL.md).

## Prerequisites
To build this, you need to have **devkitPPC** and **Python 3** installed. Instructions for installing **devkitPPC** can be found [here](https://devkitpro.org/wiki/Getting_Started), and **Python 3** can be downloaded from [here](https://www.python.org/downloads/). You also need to install **pyelf2rel** in Python (in which you specifically need at least version **1.1.0**), which can be found [here](https://pypi.org/project/pyelf2rel/).

## Building
To build, you must first add **DEVKITPPC** to your environment, in which it should be set to the `devkitPPC` folder. You can then run `make` to build the GCI files. Any combination of rules can be applied to this. You should also run `make clean` after making any changes, as files built with a previous build could cause issues.  

Examples of `make` being used:  
`make us`  
`make jp eu`  
`make us eu`  

## Special Thanks
* **PistonMiner** for helping me with many C++ questions, and overall providing a ton of in-depth technical assistance.
* **Jdaster64** for helping me with various formulas, providing logic about guard/superguard timing, and other C++ related help.
* **Muz** for drawing the banners and icons used in the save files.
* **Gibstack** for initially testing out the menu, and for confirming many battle actor names.
