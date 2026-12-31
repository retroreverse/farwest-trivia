/* VSCO.C: virtual table at 0003:1304, kept in the code segment. */
extern void far scores_destroy();

void (far * far fw_score_vtable[1])() = {
  scores_destroy
};
