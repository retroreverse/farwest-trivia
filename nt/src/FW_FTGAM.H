/* FW_FTGAM.H: the trivia game. */
#ifndef FW_FTGAM_H
#define FW_FTGAM_H

#include "FW_GAME.H"
#include "FW_OUT.H"
#include "FW_TPREF.H"
#include "FW_FTHGH.H"
#include "FW_RND.H"
#include "FW_FTSTS.H"
#include "FW_QSERV.H"

struct ftround {                    /* one per terminal                    */
     LONG score;                    /*   points since logon                */
     LONG question;                 /*   question with an error            */
     LONG detail;                   /*   the one before it, or -1          */
};

class FW_FTGam : public FW_Game {
public:
     GTCInfo **users;               /*   one per terminal                  */
     FW_Out *out;                   /*   output to the players             */
     FW_TPref *prefs;               /*   preferences of the players        */
     FW_FTHgh *scores;              /*   scores of all players             */
     FW_Rnd *random;                /*   picks questions of the demo       */
     FW_FTSts *stats;               /*   statistics                        */
     struct question current;       /*   the question                      */
     CHAR hint[QANSSIZ];            /*   what players know of the answer   */
     CHAR selected_category[QCATSIZ]; /* category in use                   */
     struct ftround *rounds;        /*   one per terminal                  */
     INT ticks;                     /*   seconds since the last hint       */
     INT finished;                  /*   question was answered             */
     INT restart;                   /*   time for the next question        */
     INT hint_count;                /*   hints given                       */
     INT unavailable;               /*   Question Server is not active     */
     LONG previous_question;        /*   number of the last question       */
     CHAR previous_category[QCATSIZ]; /* its category                      */

     FW_FTGam(GTCInfo **info,FW_Out *room,FW_TPref *preferences);
     VOID set_category();
     VOID high_list();
     VOID best_list();
     VOID prize_list();
     VOID setup();
     VOID about();
     VOID get_score();
     VOID user_list();
     VOID current_q();
     VOID send_question();
     VOID send_hint(CHAR *text);
     GBOOL check_answer(const CHAR *text);
     VOID winner();
     GBOOL try_answer(const CHAR *text);
     VOID chkans(UINT length,CHAR *value);
     INT sndtxt(UINT length,CHAR *value);
     VOID req_next();
     VOID sys_next();
     VOID sys_clear();
     VOID prev_q();
     VOID sys_ans();
     VOID sys_cfg();
     VOID sys_stats();
     VOID cat_list();
     VOID change_cat(CHAR *value);
     VOID sys_score(CHAR *value);
     VOID mail_error_report(LONG id,const CHAR *text);
     VOID q_error(UINT length,VOID *value);
     VOID get_qnum(LONG *id);
     INT read(INT reqid,struct saunam *dpk);
     INT write(struct saunam *dpk,UINT length,VOID *value);
     VOID tell_players();
     VOID clear_votes();
     VOID get_question();
     VOID new_question();
     VOID give_hint();
     VOID tick();
     VOID show_best();
     VOID show_high();
     INT count_players();
     VOID scan();
     VOID help();
     VOID show_stats();
     VOID force_next();
     VOID clear();
     VOID show_config();
     VOID add_score();
     VOID vote_next();
     VOID show_score(const CHAR *userid);
     VOID show_prizes();
     VOID score_command();
     VOID category_command();
     VOID error_report(LONG question,LONG detail);
     VOID show_numbers();
     virtual VOID entry();
     virtual INT resume();
     virtual INT command();
     virtual INT mstate();
     virtual VOID exit();
     virtual INT logon();
     virtual VOID hangup();
     VOID pay_credits();
     VOID write_high_scores();
     virtual VOID midnight();
     virtual VOID drop(const CHAR *userid);
     ~FW_FTGam();
};

#endif
