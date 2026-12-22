# Oldale attack register

The test build substitutes each south-facing design for the player in the same Fighter encounter. The test uses the original combat rules and two visual passes, with the optional native hit effect in the second pass. The movement test and eight humanoid sources remain separate.

Decode roster.b64 with base64 and zlib. The first 64 records follow catalog.json order. Each record has 512 bytes of idle tiles, 512 bytes of attack tiles and one 32-byte BGR555 palette. The 24 item records each contain 288 bytes of tiles and a 32-byte palette. All use GBA 4bpp tile order and transparent index zero. Items remain static. Run node walk/build.cjs for the additional eight directional humanoids.
