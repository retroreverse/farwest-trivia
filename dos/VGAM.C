/* VGAM.C: virtual table at 0002:32AB, kept in the code segment. */
extern void far game_base_event();
extern void far game_base_hangup();
extern void far game_base_inject();
extern void far game_base_input();
extern void far game_base_midnight();
extern void far game_base_resume();
extern void far game_delete_user_score();
extern void far game_enter();
extern void far game_finish_report();
extern void far game_handle_input();
extern void far game_logon();
extern void far game_midnight();
extern void far game_reset_round_score();
extern void far game_resume();
extern void far game_show_version();

void (far * far fw_game_vtable[15])() = {
  game_logon,
  game_enter,
  game_base_resume,
  game_base_input,
  game_resume,
  game_handle_input,
  game_finish_report,
  game_show_version,
  game_base_hangup,
  game_base_midnight,
  game_base_inject,
  game_base_event,
  game_reset_round_score,
  game_midnight,
  game_delete_user_score
};
