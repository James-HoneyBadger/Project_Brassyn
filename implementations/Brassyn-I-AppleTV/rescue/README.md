# Apple TV rescue USB

Start with the [USB boot and rescue guide](../install/usb.md). The source repository deliberately excludes Apple boot files, original factory/rescue images and Microsoft software. The rescue image is generated owner-locally from a compatible prepared 64 MiB HFS+ recovery volume using:

```sh
python3 tools/installation_kit.py build-rescue /private/recovery-hfs.raw \
  /private/hbc-rescue.img --volume-sha256 EXPECTED_SHA256 --sectors USB_SECTOR_COUNT
```

Replace placeholders with the independently verified volume SHA-256 and the target USB's measured 512-byte sector count. The tool checks HFS+ signature, exact copy, both GPT copies and records the full image digest in a .media.json file. This proves bytes, not bootability. Follow [burn/readback](../install/media.md) and independently qualify rescue boot. Never overwrite the only rescue USB.

For extraction from the original internal disk without opening the case and for restoring its exact original data, see [backup](../install/backup.md).
