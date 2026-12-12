/*
AE_SKULLS_STATUS.H

skulls.c's two calls into ae_skulls_status.c, and the one it answers (its two statics told).
*/

#ifndef __AE_SKULLS_STATUS_H
#define __AE_SKULLS_STATUS_H

/* every input of the carried-skull decision, said once a campaign level loads */
void ae_skulls_carried_inputs_log(long scenario_tag_index);

#endif
