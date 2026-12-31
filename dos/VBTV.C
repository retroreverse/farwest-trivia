/* VBTV.C: virtual table at 0001:0CEE, kept in the code segment. */
extern void far btv_destroy();

void (far * far fw_btv_vtable[1])() = {
  btv_destroy
};
