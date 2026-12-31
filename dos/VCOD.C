/* VCOD.C: virtual table at 0001:04FC, kept in the code segment. */
extern void far fw_check();
extern void far fw_codec_destroy();
extern void far fw_encode();

void (far * far fw_codec_vtable[3])() = {
  fw_encode,
  fw_check,
  fw_codec_destroy
};
