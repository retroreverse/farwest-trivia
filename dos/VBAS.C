/* VBAS.C: virtual table at 0001:1190, kept in the code segment. */
extern void far game_base_cleanup();
extern void far game_base_depart();
extern void far game_base_enter();
extern void far game_base_event();
extern void far game_base_forget();
extern void far game_base_hangup();
extern void far game_base_inject();
extern void far game_base_input();
extern void far game_base_logon();
extern void far game_base_midnight();
extern void far game_base_poll();
extern void far game_base_post_input();
extern void far game_base_resume();
extern void far game_base_status();
extern void far game_base_update();

void (far * far fw_base_vtable[15])() = {
  game_base_logon,
  game_base_enter,
  game_base_resume,
  game_base_input,
  game_base_post_input,
  game_base_status,
  game_base_poll,
  game_base_depart,
  game_base_hangup,
  game_base_midnight,
  game_base_inject,
  game_base_event,
  game_base_forget,
  game_base_update,
  game_base_cleanup
};
