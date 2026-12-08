#include <stddef.h>
#include "piece_table/piece_table.h"
#include "normal_mode/motions.h"
#include "global.h"
#include "tab.h"

Coordinate (*do_motion[NUM_CHARS])(EditorState*);

static Coordinate handle_h(EditorState* es)
{
	Tab* t = es->active_tab;
	if (t == NULL || t->pt == NULL)
	{
		return (Coordinate) {.x = -1, .y = -1};
	}

	Coordinate r;
	r.y = t->y;
	r.x = t->x;
	r.x2 = -1;
	r.y2 = -1;

	int line_index = pt_get_line_index(t->pt, r.y);
	if (line_index < 0)
	{
		return (Coordinate) {.x = -1, .y = -1};
	}

	if (r.x > 0)
	{
		if (r.x - es->action_repeat < 0)
		{
			r.x = 0;
		}
		else
		{
			r.x -= es->action_repeat;
		}
	}

	return r;
}

static Coordinate handle_j(EditorState* es)
{
	Tab* t = es->active_tab;
	if (t == NULL || t->pt == NULL || t->pt->pieces == NULL || t->pt->pieces->elt == NULL)
	{
		return (Coordinate) {.x = -1, .y = -1};
	}

	int line_index = pt_get_line_index(t->pt, t->y);
	if (line_index < 0)
	{
		return (Coordinate) {.x = -1, .y = -1};
	}

	Coordinate r;
	r.x = t->x;
	r.y = t->y;
	r.x2 = -1;
	r.y2 = -1;

	int num_lines_in_document = ((Piece*) t->pt->pieces->elt)->lines_contained;
	if (r.y + es->action_repeat > num_lines_in_document)
	{
		es->action_repeat = num_lines_in_document - r.y;
	}
	int line_below_index = pt_get_line_index(t->pt, r.y + es->action_repeat);

	// if we are jumping to the last line and its empty then pt_iterator_init will fail, so we need to handle that
	PieceIterator pi;
	if (line_below_index > 0 && (pt_iterator_init(t->pt, &pi, line_below_index) || ((Piece*) t->pt->pieces->elt)->chars_contained == line_below_index))
	{
		int i = line_below_index;
		if (((Piece*) t->pt->pieces->elt)->chars_contained != line_below_index)
		{
			char c = pt_iterate(&pi);
			for (; c != '\n' && c != '\0'; c = pt_iterate(&pi), i++) {}
		}

		if (i - line_below_index - 1 <= t->saved_x_index)
		{
			i -= line_below_index + 1;
		}
		else
		{
			i = t->saved_x_index;
		}
		if (i < 0)
		{
			r.x = 0;
		}
		else
		{
			r.x = i;
		}

		r.y += es->action_repeat;
	}

	return r;
}

static Coordinate handle_k(EditorState* es)
{
	Tab* t = es->active_tab;
	if (t == NULL || t->pt == NULL)
	{
		return (Coordinate) {.x = -1, .y = -1};
	}

	if (t->y - es->action_repeat < 0)
	{
		es->action_repeat = t->y;
	}

	Coordinate r;
	r.x = t->x;
	r.y = t->y;
	r.x2 = -1;
	r.y2 = -1;

	int line_above_index = pt_get_line_index(t->pt, r.y - es->action_repeat);
	PieceIterator pi;

	if (r.y > 0 && line_above_index >= 0 && pt_iterator_init(t->pt, &pi, line_above_index))
	{
		int i = line_above_index;
		char c = pt_iterate(&pi);
		for (; c != '\n' && c != '\0'; c = pt_iterate(&pi), i++) {}
		if (i - line_above_index - 1 <= t->saved_x_index)
		{
			i -= line_above_index + 1;
		}
		else
		{
			i = t->saved_x_index;
		}
		if (i < 0)
		{
			r.x = 0;
		}
		else
		{
			r.x = i;
		}

		r.y -= es->action_repeat;
	}

	return r;
}

static Coordinate handle_l(EditorState* es)
{
	Tab* t = es->active_tab;
	if (t == NULL || t->pt == NULL)
	{
		return (Coordinate) {.x = -1, .y = -1};
	}

	int line_index = pt_get_line_index(t->pt, t->y);
	if (line_index < 0)
	{
		return (Coordinate) {.x = -1, .y = -1};
	}

	Coordinate r;
	r.y = t->y;
	r.x = t->x;
	r.x2 = -1;
	r.y2 = -1;

	PieceIterator pi;
	if (pt_iterator_init(t->pt, &pi, line_index + r.x))
	{
		char c = pt_iterate(&pi);
		int i = 0;
		for (; c != '\0' && c != '\n' && i < es->action_repeat; i++, c = pt_iterate(&pi), r.x++) {}

		if (i > 0)
		{
			if (c == '\n' || c == '\0')
			{
				r.x--;
			}
		}
	}

	return r;
}

static Coordinate handle_dollar_sign(EditorState* es)
{
	Tab* t = es->active_tab;
	if (t == NULL || t->pt == NULL)
	{
		return (Coordinate) {.x = -1, .y = -1};
	}

	int line_index = pt_get_line_index(t->pt, t->y);
	if (line_index < 0)
	{
		return (Coordinate) {.x = -1, .y = -1};
	}

	Coordinate r;
	r.x = t->x;
	r.y = t->y;
	r.x2 = -1;
	r.y2 = -1;

	PieceIterator pi;
	if (pt_iterator_init(t->pt, &pi, line_index))
	{
		int len = 0;
		char c = pt_iterate(&pi);
		for (; c != '\n' && c != '\0'; len++, c = pt_iterate(&pi)) {}
		r.x = len - 1;
	}

	return r;
}

static Coordinate handle_zero(EditorState* es)
{
	if (es->active_tab == NULL)
	{
		return (Coordinate) {.x = -1, .y = -1};
	}

	return (Coordinate) {.x = 0, .y = es->active_tab->y};
}

static Coordinate handle_percent_sign(EditorState* es)
{
	Tab* t = es->active_tab;
	if (t == NULL || t->pt == NULL)
	{
		return (Coordinate) {.x = -1, .y = -1};
	}

	int line_index = pt_get_line_index(t->pt, t->y);
	if (line_index < 0)
	{
		return (Coordinate) {.x = -1, .y = -1};
	}

	char c = pt_get(t->pt, line_index + t->x);
	char looking_for;
	int delta;
	if (c == '(' || c == '[' || c == '{')
	{
		delta = 1;

		if (c == '(')
		{
			looking_for = ')';
		}
		else if (c == '[')
		{
			looking_for = ']';
		}
		else
		{
			looking_for = '}';
		}
	}
	else if (c == ')' || c == ']' || c== '}')
	{
		delta = -1;

		if (c == ')')
		{
			looking_for = '(';
		}
		else if (c == ']')
		{
			looking_for = '[';
		}
		else
		{
			looking_for = '{';
		}
	}
	else
	{
		return (Coordinate) {.x = -1, .y = -1};
	}

	Coordinate r;
	r.x = t->x;
	r.y = t->y;
	r.x2 = -1;
	r.y2 = -1;

	bool found = false;
	int counter = -1; // starting at negative one because the first character we see is the one the user pressed '%' on
			  // and we need to exclude it from the counter
	for (int y_index = r.y; y_index >= 0 && pt_get_line_index(t->pt, y_index) != -1; y_index += delta)
	{
		int line_we_are_on = pt_get_line_index(t->pt, y_index);
		int len = 0;
		PieceIterator pi;
		if (pt_iterator_init(t->pt, &pi, line_we_are_on))
		{
			char c2 = pt_iterate(&pi);
			for (len = 0; c2 != '\0' && c2 != '\n'; c2 = pt_iterate(&pi), len++) {}
		}

		int x_index;
		if (y_index == r.y)
		{
			x_index = r.x;
		}
		else if (delta == 1)
		{
			x_index = 0;
		}
		else
		{
			x_index = len - 1;
		}
		
		if (pt_iterator_init(t->pt, &pi, line_we_are_on + x_index))
		{
			char c2;
			if (delta == 1)
			{
				c2 = pt_iterate(&pi);
			}
			else
			{
				c2 = pt_iterate_backwards(&pi);
			}

			for (; c2 != '\0' && x_index >= 0 && x_index < len; x_index += delta)
			{
				if (c2 == looking_for)
				{
					if (counter == 0)
					{
						found = true;
						r.x = x_index;
						r.y = y_index;
						break;
					}
					else
					{
						counter--;
					}
				}
				else if (c2 == c)
				{
					counter++;
				}

				if (delta == 1)
				{
					c2 = pt_iterate(&pi);
				}
				else
				{
					c2 = pt_iterate_backwards(&pi);
				}
			}
		}
		if (found)
		{
			break;
		}
	}

	return r;
}

// final_offset -> the final result will be adjusted in the direction of delta by this amount
static Coordinate character_finder_helper(EditorState* es, int delta, int final_offset)
{
	Tab* t = es->active_tab;
	if (t == NULL)
	{
		return (Coordinate) {.x = -1, .y = -1};
	}

	int line_index = pt_get_line_index(t->pt, t->y);
	if (line_index < 0)
	{
		return (Coordinate) {.x = -1, .y = -1};
	}

	Coordinate r;
	r.x = t->x;
	r.y = t->y;
	r.x2 = -1;
	r.y2 = -1;

	PieceIterator pi;
	if (pt_iterator_init(t->pt, &pi, line_index + t->x))
	{
		char c;
		int x = r.x;
		// skipping a character because if we do f( and the cursor is currently on a '(' we want to find the next one
		if (delta == 1)
		{
			c = pt_iterate(&pi);
			c = pt_iterate(&pi);
			x++;
		}
		else
		{
			c = pt_iterate_backwards(&pi);
			c = pt_iterate_backwards(&pi);
			x--;
		}

		while (es->action_repeat > 0)
		{
			while (c != '\n' && c != '\0' && c != es->target)
			{
				if (delta == 1)
				{
					c = pt_iterate(&pi);
					x++;
				}
				else
				{
					c = pt_iterate_backwards(&pi);
					x--;
				}
			}
			if (c == es->target)
			{
				es->action_repeat--;
				r.x = x;
				if (delta == 1)
				{
					c = pt_iterate(&pi);
					x++;
				}
				else
				{
					c = pt_iterate_backwards(&pi);
					x--;
				}
			}
			else
			{
				break;
			}
		}
	}

	if (r.x != t->x)
	{
		r.x += delta * final_offset;
	}

	return r;
}

static Coordinate handle_f(EditorState* es)
{
	return character_finder_helper(es, 1, 0);
}

static Coordinate handle_t(EditorState* es)
{
	return character_finder_helper(es, 1, -1);
}

static Coordinate handle_F(EditorState* es)
{
	return character_finder_helper(es, -1, 0);
}

static Coordinate handle_T(EditorState* es)
{
	return character_finder_helper(es, -1, -1);
}

static Coordinate handle_w(EditorState* es)
{
	Coordinate r;
	r.x = -1;
	r.y = -1;
	r.x2 = -1;
	r.y2 = -1;
	Tab* t = es->active_tab;
	if (t == NULL)
	{
		return r;
	}

	int line_index = pt_get_line_index(t->pt, t->y);
	if (line_index < 0)
	{
		return r;
	}

	PieceIterator pi;
	if (!pt_iterator_init(t->pt, &pi, line_index + t->x))
	{
		return r;
	}

	r.y = t->y;
	r.x = t->x;
	Coordinate last;
	last.x = t->x;
	last.y = t->y;
	last.x2 = -1;
	last.y2 = -1;
	char c = pt_iterate(&pi);
	for (int i = 0; i < es->action_repeat; i++)
	{
		if (is_valid_name_character(c))
		{
			while (is_valid_name_character(c))
			{
				c = pt_iterate(&pi);
				last.x = r.x;
				r.x++;
			}
		}
		else
		{
			while (!is_valid_name_character(c) && c != '\0' && c != ' ' && c != '\n')
			{
				c = pt_iterate(&pi);
				last.x = r.x;
				r.x++;
			}
		}

		while (c == ' ')
		{
			last.x = r.x;
			r.x++;
			c = pt_iterate(&pi);
		}
	}

	if (last.x == t->x && last.y == t->y)
	{
		if (c == '\n')
		{
			r.y++;
			r.x = 0;
		}
		return r;
	}
	else
	{
		return last;
	}
}

static Coordinate handle_d(EditorState* es)
{
	Coordinate r;
	r.x = -1;
	r.y = -1;
	r.x2 = -1;
	r.y2 = -1;
	Tab* t = es->active_tab;
	if (t == NULL)
	{
		return r;
	}

	PieceIterator pi;
	int line_index = pt_get_line_index(t->pt, t->y);
	if (line_index < 0)
	{
		return r;
	}

	if (!pt_iterator_init(t->pt, &pi, line_index))
	{
		return r;
	}

	int x = 0;
	for (char c = pt_iterate(&pi); c != '\n' && c != '\0'; c = pt_iterate(&pi), x++) {}

	r.x = 0;
	r.y = t->y;
	r.x2 = x;
	r.y2 = t->y;

	return r;
}

static Coordinate handle_i(EditorState* es)
{
	Coordinate r;
	Tab* t = es->active_tab;
	if (t == NULL)
	{
		return (Coordinate){.x = -1, .y = -1, .x2 = -1, .y2 = -1};
	}

	int line_index = pt_get_line_index(t->pt, t->y);
	if (line_index < 0)
	{
		return (Coordinate){.x = -1, .y = -1, .x2 = -1, .y2 = -1};
	}

	char left;
	char right;
	if (es->target == '[' || es->target == ']')
	{
		left = '[';
		right = ']';
	}
	else if (es->target == '{' || es->target == '}')
	{
		left = '{';
		right = '}';
	}
	else if (es->target == '(' || es->target == ')')
	{
		left = '(';
		right = ')';
	}
	else
	{
		return (Coordinate){.x = -1, .y = -1, .x2 = -1, .y2 = -1};
	}

	int start_index = line_index + t->x;
	int end_index = line_index + t->x;

	PieceIterator pi;
	if (!pt_iterator_init(t->pt, &pi, start_index))
	{
		return (Coordinate){.x = -1, .y = -1, .x2 = -1, .y2 = -1};
	}

	char c = pt_iterate_backwards(&pi);
	for (int i = 0; c != '\0' && i < es->action_repeat; i++)
	{
		while (c != '\0' && c != left)
		{
			c = pt_iterate_backwards(&pi);
			start_index--;
		}
		c = pt_iterate_backwards(&pi);
		start_index--;
	}
	start_index += 2;

	if (c == '\0')
	{
		return (Coordinate){.x = -1, .y = -1, .x2 = -1, .y2 = -1};
	}

	if (!pt_iterator_init(t->pt, &pi, line_index + t->x))
	{
		return (Coordinate){.x = -1, .y = -1, .x2 = -1, .y2 = -1};
	}

	c = pt_iterate(&pi);
	for (int i = 0; c != '\0' && i < es->action_repeat; i++)
	{
		while (c != '\0' && c != right)
		{
			c = pt_iterate(&pi);
			end_index++;
		}
		c = pt_iterate(&pi);
		end_index++;
	}
	end_index -= 2;

	if (c == '\0')
	{
		return (Coordinate){.x = -1, .y = -1, .x2 = -1, .y2 = -1};
	}

	r.y = pt_get_line_index_inverse(t->pt, start_index);
	r.y2 = pt_get_line_index_inverse(t->pt, end_index);

	line_index = pt_get_line_index(t->pt, r.y);
	if (line_index < 0)
	{
		return (Coordinate){.x = -1, .y = -1, .x2 = -1, .y2 = -1};
	}
	r.x = start_index - line_index;

	line_index = pt_get_line_index(t->pt, r.y2);
	if (line_index < 0)
	{
		return (Coordinate){.x = -1, .y = -1, .x2 = -1, .y2 = -1};
	}
	r.x2 = end_index - line_index;

	return r;
}

static Coordinate handle_g(EditorState* es)
{
	(void) es;
	return (Coordinate) {.x = 0, .y = 0, .x2 = -1, .y2 = -1};
}

static Coordinate handle_G(EditorState* es)
{
	Tab* t = es->active_tab;
	if (t == NULL)
	{
		return (Coordinate) {.x = -1, .y = -1, .x2 = -1, .y2 = -1};
	}

	int num_lines = pt_get_num_lines(t->pt);
	if (num_lines < 0)
	{
		return (Coordinate) {.x = -1, .y = -1, .x2 = -1, .y2 = -1};
	}

	return (Coordinate) {.x = 0, .y = num_lines - 1, .x2 = -1, .y2 = -1};
}

void initialize_normal_mode_motions(void)
{
	for (int i = 0; i < NUM_CHARS; i++)
	{
		do_motion[i] = NULL;
	}

	do_motion['f'] = &handle_f;
	do_motion['t'] = &handle_t;
	do_motion['F'] = &handle_F;
	do_motion['T'] = &handle_T;
	do_motion['h'] = &handle_h;
	do_motion['j'] = &handle_j;
	do_motion['k'] = &handle_k;
	do_motion['l'] = &handle_l;
	do_motion['$'] = &handle_dollar_sign;
	do_motion['0'] = &handle_zero;
	do_motion['%'] = &handle_percent_sign;
	do_motion['w'] = &handle_w;
	do_motion['d'] = &handle_d;
	do_motion['i'] = &handle_i;
	do_motion['g'] = &handle_g;
	do_motion['G'] = &handle_G;
}

Coordinate get_target_index(EditorState* es, char motion)
{
	if ((int) motion < 0 || do_motion[(int) motion] == NULL)
	{
		return (Coordinate) {.x = -1, .y = -1};
	}

	return (*(do_motion[(int) motion]))(es);
}
