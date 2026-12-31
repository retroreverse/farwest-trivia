/* VCHK.C: virtual table at 0001:0218, kept in the code segment. */
extern void far fw_base_destroy();
extern void far memory_report_failure();

void (far * far fw_check_vtable[3])() = {
  memory_report_failure,
  memory_report_failure,
  fw_base_destroy
};
