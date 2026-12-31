/*
AE_HINT_THREADS.INC

SQUAD HINTS: what the level's scripts wait for, read from the threads asleep in a sleep_until (included by source/hs/hs_runtime.c,
whose thread and stack structures it reads). Reads only: no thread, global or volume is changed.
*/

#include "../../port/linux/game/ae_hint_rules.h"

/* the condition of each thread asleep in a sleep_until, the innermost one; how many */
int ae_hint_threads_waiting(long *conditions, int most)
{
	long thread_index;
	int count = 0;

	if (!hs_runtime_globals.initialized)
		return 0;
	for (thread_index = data_next_index(hs_thread_data, NONE); thread_index != NONE && count < most;
		thread_index = data_next_index(hs_thread_data, thread_index))
	{
		struct hs_thread_datum *thread = hs_thread_get(thread_index);
		struct hs_stack_frame *frame;
		int depth = 0;

		/* (asleep for good, or done) */
		if (thread->sleep_until < 0 || !valid_thread(thread))
			continue;
		for (frame = thread->stack; frame && frame->previous && depth < 64; frame = frame->previous, depth++)
		{
			struct hs_syntax_node const *call = (struct hs_syntax_node const *)datum_try_and_get(hs_syntax_data, frame->expression_index);
			struct hs_syntax_node const *name;

			if (!call)
				break;
			if (TEST_FLAG(call->flags, _hs_syntax_node_script_bit) || TEST_FLAG(call->flags, _hs_syntax_node_primitive_bit) ||
				call->function_index != _hs_function_sleep_until)
			{
				continue;
			}
			name = (struct hs_syntax_node const *)datum_try_and_get(hs_syntax_data, call->data);
			if (name && name->next_node_index != NONE)
				conditions[count++] = name->next_node_index;
			break;
		}
	}
	return count;
}

static int ae_hint_function_op(char const *name)
{
	static struct { char const *name; int op; } const ops[] =
	{
		{ "and", AE_HINT_OP_ANY_OF }, { "or", AE_HINT_OP_ANY_OF }, { "begin", AE_HINT_OP_ANY_OF }, { "not", AE_HINT_OP_NOT },
		{ "=", AE_HINT_OP_EQUAL }, { "!=", AE_HINT_OP_NOT_EQUAL }, { ">", AE_HINT_OP_GREATER }, { ">=", AE_HINT_OP_GREATER },
		{ "<", AE_HINT_OP_LESS }, { "<=", AE_HINT_OP_LESS }, { "volume_test_objects", AE_HINT_OP_VOLUME_ANY },
		{ "volume_test_object", AE_HINT_OP_VOLUME_ANY }, { "volume_test_objects_all", AE_HINT_OP_VOLUME_ALL },
		{ "players", AE_HINT_OP_PLAYERS }, { "list_get", AE_HINT_OP_FIRST_OF }, { "unit", AE_HINT_OP_FIRST_OF },
		{ "device_get_position", AE_HINT_OP_DEVICE_VALUE }, { "device_group_get", AE_HINT_OP_GROUP_VALUE }
	};
	int at;

	for (at = 0; at < (int)(sizeof(ops) / sizeof(ops[0])); at++)
	{
		if (!strcmp(name, ops[at].name))
			return ops[at].op;
	}
	return AE_HINT_OP_OTHER;
}

/* one expression for ae_hint_rules (context: none) */
int ae_hint_threads_node(void *context, long expression, struct ae_hint_node *node)
{
	struct hs_syntax_node const *at = expression == NONE ? NULL :
		(struct hs_syntax_node const *)datum_try_and_get(hs_syntax_data, expression);
	struct hs_syntax_node const *name;

	(void)context;
	if (!at)
		return 0;
	node->op = AE_HINT_OP_OTHER;
	node->first = NONE;
	node->next = at->next_node_index;
	node->index = NONE;
	node->value = 0.0f;
	if (TEST_FLAG(at->flags, _hs_syntax_node_global_bit))
	{
		char const *global = hs_global_get_name(at->short_value);

		/* (the counter the level steps its guide points by) */
		if (global && !strncmp(global, "g_breadcrumb", 12))
			node->op = AE_HINT_OP_GUIDE;
		return 1;
	}
	if (TEST_FLAG(at->flags, _hs_syntax_node_primitive_bit))
	{
		if (at->constant_type == _hs_type_trigger_volume || at->constant_type == _hs_type_device_group)
		{
			node->op = at->constant_type == _hs_type_trigger_volume ? AE_HINT_OP_VOLUME : AE_HINT_OP_GROUP;
			node->index = at->short_value;
		}
		else if (HS_TYPE_IS_OBJECT_NAME(at->constant_type))
		{
			node->op = AE_HINT_OP_DEVICE;
			node->index = at->short_value;
		}
		else if (at->constant_type == _hs_type_real)
		{
			node->op = AE_HINT_OP_NUMBER;
			node->value = at->real_value;
		}
		else if (at->constant_type == _hs_type_short_integer || at->constant_type == _hs_type_long_integer)
		{
			node->op = AE_HINT_OP_NUMBER;
			node->value = at->constant_type == _hs_type_short_integer ? (float)at->short_value : (float)at->data;
		}
		return 1;
	}
	if (TEST_FLAG(at->flags, _hs_syntax_node_script_bit))
	{
		struct scenario *scenario = global_scenario_get();
		struct hs_script const *script;

		if (at->script_index < 0 || at->script_index >= scenario->hs_scripts.count)
			return 1;
		script = TAG_BLOCK_GET_ELEMENT(&scenario->hs_scripts, at->script_index, struct hs_script);
		/* (player0 and its like; else the script's body) */
		if (!strncmp(script->name, "player", 6) && script->name[6] >= '0' && script->name[6] <= '3' && !script->name[7])
			node->op = AE_HINT_OP_PLAYERS;
		else
		{
			node->op = AE_HINT_OP_ANY_OF;
			node->first = script->root_expression_index;
		}
		return 1;
	}
	{
		struct hs_function_definition *function = mcc_script_function(at->function_index);

		if (!function && (word)at->function_index < hs_function_table_count)
			function = hs_function_get(at->function_index);
		if (function && function->name)
			node->op = ae_hint_function_op(function->name);
		name = (struct hs_syntax_node const *)datum_try_and_get(hs_syntax_data, at->data);
		if (name)
			node->first = name->next_node_index;
	}
	return 1;
}
