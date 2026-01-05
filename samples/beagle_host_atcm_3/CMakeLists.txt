
cmake_minimum_required(VERSION 3.20.0)

find_package(Zephyr REQUIRED HINTS $ENV{ZEPHYR_BASE})
project(beagle_host_atcm)

target_sources(app PRIVATE src/main.c)



























#zephyr_code_relocate(FILES src/main.c LOCATION SRAMKB_TEXT)
#zephyr_code_relocate(FILES src/main.c LOCATION DRAM_RODATA)
#zephyr_code_relocate(FILES src/main.c LOCATION RAM_BSS NOKEEP)
#zephyr_code_relocate(FILES src/main.c LOCATION RAM_DATA NOKEEP)
#zephyr_code_relocate(FILES src/main.c LOCATION RAM_RODATA NOKEEP)
#zephyr_code_relocate(FILES src/main.c LOCATION DRAM_SW_ISR_TABLE)
#zephyr_code_relocate(FILES src/main.c LOCATION BTCM_TEXT)
#zephyr_code_relocate(FILES src/main.c LOCATION RAM_TEXT)
# move bluetooth buffers/large data to DDR (data + bss)
#zephyr_code_relocate(LIBRARY subsys__bluetooth__host LOCATION DRAM_DATA)
#zephyr_code_relocate(LIBRARY subsys__bluetooth__host LOCATION DRAM_BSS)
#zephyr_code_relocate(LIBRARY subsys__bluetooth__host LOCATION DRAM_RODATA)
#zephyr_code_relocate(LIBRARY subsys__bluetooth__host LOCATION SRAMKB_TEXT)
#zephyr_code_relocate(LIBRARY subsys__bluetooth__host LOCATION SRAMKB_RODATA)
#zephyr_code_relocate(LIBRARY subsys__bluetooth__host LOCATION RAM_DATA NOKEEP)
#zephyr_code_relocate(LIBRARY subsys__bluetooth__host LOCATION RAM_BSS NOKEEP)
#zephyr_code_relocate(LIBRARY subsys__bluetooth__host LOCATION RAM_RODATA NOKEEP)
#zephyr_code_relocate(LIBRARY subsys__bluetooth__host LOCATION DRAM_TEXT)
#zephyr_code_relocate(LIBRARY subsys__bluetooth__common LOCATION DRAM_DATA)
#zephyr_code_relocate(LIBRARY subsys__bluetooth__common LOCATION DRAM_BSS)
#zephyr_code_relocate(LIBRARY subsys__bluetooth__common LOCATION SRAMKB_TEXT)
#zephyr_code_relocate(LIBRARY subsys__bluetooth__common LOCATION SRAMKB_RODATA)
#zephyr_code_relocate(LIBRARY subsys__bluetooth__common LOCATION RAM_DATA NOKEEP)
#zephyr_code_relocate(LIBRARY subsys__bluetooth__common LOCATION RAM_BSS NOKEEP)
#zephyr_code_relocate(LIBRARY subsys__bluetooth__common LOCATION RAM_RODATA NOKEEP)
#zephyr_code_relocate(LIBRARY subsys__bluetooth__common LOCATION DRAM_TEXT)
#zephyr_code_relocate(LIBRARY subsys__bluetooth__common LOCATION DRAM_DATA_BSS)
#zephyr_code_relocate(FILES /home/imran/zephyrproject/subsys/bluetooth/host/*.c LOCATION BTCM_TEXT)
#zephyr_code_relocate(FILES /home/imran/zephyrproject/subsys/bluetooth/controller/hci/*.c LOCATION BTCM_TEXT)
#zephyr_code_relocate(FILES /home/imran/zephyrproject/subsys/bluetooth/host/*.c LOCATION DRAM_DATA)
#zephyr_code_relocate(FILES /home/imran/zephyrproject/subsys/bluetooth/host/*.c LOCATION DRAM_RODATA)
#zephyr_code_relocate(FILES /home/imran/zephyrproject/subsys/bluetooth/host/*.c LOCATION DRAM_BSS)
#zephyr_code_relocate(FILES /home/imran/zephyrproject/subsys/bluetooth/controller/hci/*.c LOCATION DRAM_DATA)
#zephyr_code_relocate(FILES /home/imran/zephyrproject/subsys/bluetooth/controller/hci/*.c LOCATION DRAM_BSS)
#zephyr_code_relocate(FILES /home/imran/zephyrproject/subsys/bluetooth/controller/hci/*.c LOCATION DRAM_RODATA)
#zephyr_code_relocate(FILES /home/imran/zephyrproject/subsys/bluetooth/common/*.c LOCATION BTCM_TEXT)


