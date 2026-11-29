#ifdef OPT_FULL
# define OPT_GRAYFONT
# define OPT_ROTATE
# define OPT_CPUSPEED
# define OPT_BOOLEAN
# define OPT_SPEAK
# define OPT_SHARED_ACTIONS_QUEUE
#endif  /*  */

#define OPT_GRAYFONT
//#define OPT_ROTATE
#define OPT_CPUSPEED
#define OPT_BOOLEAN
#define OPT_SPEAK
#define OPT_SHARED_ACTIONS_QUEUE
    
#ifdef OPT_SPEAK
# undef OPT_SHARED_ACTION_QUEUE
# define OPT_SHARED_ACTION_QUEUE
#endif  /*  */
    
