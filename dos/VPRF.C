/* VPRF.C: virtual table at 0003:0537, kept in the code segment. */
extern void far preferences_destroy();

void (far * far fw_pref_vtable[1])() = {
  preferences_destroy
};
