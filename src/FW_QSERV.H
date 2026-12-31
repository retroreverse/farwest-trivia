/* FW_QSERV.H: services of the Farwest Question Server (FW_QSERV.DLL). */
#ifndef FW_QSERV_H
#define FW_QSERV_H

#define QCATSIZ 24                  /* size of a category name             */
#define QANSSIZ 80                  /* size of an answer                   */
#define QTXTSIZ 800                 /* size of a question                  */
#define DEMOQS 25                   /* questions of the demo               */

struct question {                   /* a question                          */
     LONG id;                       /*   its number; 0 = none              */
     ULONG reward;                  /*   points for the answer             */
     CHAR category[QCATSIZ];        /*   its category                      */
     CHAR answer[QANSSIZ];          /*   the answer                        */
     CHAR prompt[QTXTSIZ];          /*   the question                      */
};

extern "C" {
GBOOL FW_qserv_active(VOID);
LONG FW_qserv_get_num_questions(VOID);
GBOOL FW_qserv_category_exists(const CHAR *category);
CHAR *FW_qserv_get_next_category(const CHAR *category);
VOID FW_qserv_get_question(struct question *q,LONG id);
VOID FW_qserv_get_random_question(struct question *q,const CHAR *category);
}

#endif
