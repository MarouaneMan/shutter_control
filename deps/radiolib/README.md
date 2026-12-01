# RadioLib

This directory contains the CC1101 driver and the RadioLib files needed to build the shutter firmware with Arduino on ESP32. RadioLib is by Jan Gromeš and contributors. [RadioLib project](https://github.com/jgromes/RadioLib) · [MIT license](license.txt)

The files came from the upstream `master` branch at commit `be40bede02f6742ed555406cf297d25ca17f9deb`. [GitHub commit](https://github.com/jgromes/RadioLib/commit/be40bede02f6742ed555406cf297d25ca17f9deb)

The [public header](src/RadioLib.h) is a project-specific entry point that exposes the CC1101 driver through `#include <RadioLib.h>`. The driver and its dependencies are unchanged and keep their upstream paths under `src/`. The project Makefile passes this directory to Arduino CLI as a local library.
