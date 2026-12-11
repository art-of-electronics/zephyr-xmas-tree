/**
 * @file main.c
 * @brief Application entry point and shared animation state.
 */

/*****************************************************************************
                                    INCLUDES
*****************************************************************************/
#include "ctree.h"


/*****************************************************************************
                           INTERFACE IMPLEMENTATION
*****************************************************************************/
/* Two application workers are statically created in button.c and led_engine.c. */
atomic_t ctree_active_pattern = ATOMIC_INIT(CTREE_PATTERN_STATIC);

/**
 * @brief Application entry point; workers are statically created.
 * @return 0.
 */
int main(void)
{
    return 0;
}
