"""
The sha256 hashes of various files
"""

# Firmware update files distributed by Nikon
NIKON_UPDATE = {
    "Z_6II": {
        # Z6_2_0170.bin
        "1.70": "5a9640b4c07abe1ecbf5a52655cbec6b893bba045bb2a1a1d21055b9f8f9d06d",
    },
}

# The bootloader, which sits in the flash's first 128 KB
FLASH_BOOTLOADER = {
    "Z_6II": {
        "DSC BootLoader 0.03": "81a63afc61a42dcc1abea66b269c197f821d1242dd717c827235ee3e53db500d",
        "emulator stand-in": "de9045f4a10e16be1736f46f503dfa2db4a4989d5341f8ea58cb97fc9067568c",
    },
}

# The master firmware image as it sits in the flash from 0x20000
# as (length, sha256 of all but its last two bytes).
# (The last two bytes are a checksum which the updater doesn't write.)
FLASH_FIRMWARE = {
    "Z_6II": {
        "1.70": (0x24F47BA, "7b85aa96ea25d6b23481627313082476619ccb4dd3634a585de4ed896d350071"),
    },
}
