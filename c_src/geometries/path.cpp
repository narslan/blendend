#include "path.h"
#include "../canvas/canvas.h"
#include "../nif/nif_resource.h"
#include "../nif/nif_util.h"
#include "../styles/styles.h"
#include "blend2d/core/path.h"
#include "matrix2d.h"

#include <array>
#include <blend2d/blend2d.h>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <string_view>
#include <vector>

ERL_NIF_TERM
path_new(ErlNifEnv* env, int argc, [[maybe_unused]] const ERL_NIF_TERM argv[])
{
	if(argc != 0) {
		return enif_make_badarg(env);
	}

	auto res = NifResource<Path>::alloc();
	// BLPath is default-constructed as part of Path; no heap alloc needed.

	return make_result_ok(env, NifResource<Path>::make(env, res));
}

bool cmd_from_term(ErlNifEnv* env, ERL_NIF_TERM term, uint32_t* out)
{
	char atom[32];
	if(!enif_get_atom(env, term, atom, sizeof(atom), ERL_NIF_UTF8)) {
		return false;
	}

	if(std::strcmp(atom, "move_to") == 0) {
		*out = BL_PATH_CMD_MOVE;
		return true;
	}
	if(std::strcmp(atom, "line_to") == 0) {
		*out = BL_PATH_CMD_LINE;
		return true;
	}
	if(std::strcmp(atom, "quad_to") == 0) {
		*out = BL_PATH_CMD_QUAD;
		return true;
	}
	if(std::strcmp(atom, "cubic_to") == 0) {
		*out = BL_PATH_CMD_CUBIC;
		return true;
	}
	if(std::strcmp(atom, "conic_to") == 0) {
		*out = BL_PATH_CMD_CONIC;
		return true;
	}
	if(std::strcmp(atom, "close") == 0) {
		*out = BL_PATH_CMD_CLOSE;
		return true;
	}

	return false;
}

static bool parse_geometry_direction(ErlNifEnv* env, ERL_NIF_TERM term, BLGeometryDirection* out)
{
	char atom[16];
	if(!enif_get_atom(env, term, atom, sizeof(atom), ERL_NIF_UTF8)) {
		return false;
	}

	if(std::strcmp(atom, "cw") == 0) {
		*out = BL_GEOMETRY_DIRECTION_CW;
		return true;
	}
	if(std::strcmp(atom, "ccw") == 0) {
		*out = BL_GEOMETRY_DIRECTION_CCW;
		return true;
	}
	if(std::strcmp(atom, "none") == 0) {
		*out = BL_GEOMETRY_DIRECTION_NONE;
		return true;
	}

	return false;
}

static bool parse_optional_matrix(ErlNifEnv* env, ERL_NIF_TERM term, const Matrix2D** out)
{
	// Treat :nil as "no matrix"
	if(enif_is_atom(env, term)) {
		char atom[8];
		if(enif_get_atom(env, term, atom, sizeof(atom), ERL_NIF_UTF8) &&
		   std::strcmp(atom, "nil") == 0) {
			*out = nullptr;
			return true;
		}
	}

	auto matrix = NifResource<Matrix2D>::get(env, term);
	if(matrix == nullptr) {
		return false;
	}

	*out = matrix;
	return true;
}

static BLStrokeOptions default_stroke_opts()
{
	BLStrokeOptions opts;
	//bl_stroke_options_init(&opts);
	opts.set_width(1.0f);
	opts.set_miter_limit(4.0);
	opts.set_start_cap(BL_STROKE_CAP_BUTT);
	opts.set_end_cap(BL_STROKE_CAP_BUTT);
	opts.set_join(BL_STROKE_JOIN_MITER_CLIP);
	opts.set_transform_order(BL_STROKE_TRANSFORM_ORDER_AFTER);
	opts.set_dash_offset(0.0f);
	return opts;
}

static bool parse_transform_order(ErlNifEnv* env, ERL_NIF_TERM term, BLStrokeTransformOrder* out)
{
	static constexpr std::array<std::pair<std::string_view, BLStrokeTransformOrder>, 2> kOrders = {{
	    {"after", BL_STROKE_TRANSFORM_ORDER_AFTER},
	    {"before", BL_STROKE_TRANSFORM_ORDER_BEFORE},
	}};
	return parse_atom_enum(env, term, kOrders, out);
}

static bool parse_stroke_options(ErlNifEnv* env, ERL_NIF_TERM term, BLStrokeOptions* out)
{
	if(enif_is_atom(env, term)) {
		char atom[8];
		if(enif_get_atom(env, term, atom, sizeof(atom), ERL_NIF_UTF8) &&
		   std::strcmp(atom, "nil") == 0) {
			*out = default_stroke_opts();
			return true;
		}
	}

	if(!enif_is_list(env, term))
		return false;

	BLStrokeOptions opts = default_stroke_opts();
	bool ok = true;

	ERL_NIF_TERM list = term, head, tail;
	while(enif_get_list_cell(env, list, &head, &tail)) {
		const ERL_NIF_TERM* tup;
		int arity;
		if(!enif_get_tuple(env, head, &arity, &tup) || arity != 2) {
			ok = false;
			list = tail;
			continue;
		}

		char key[64];
		if(!enif_get_atom(env, tup[0], key, sizeof(key), ERL_NIF_UTF8)) {
			ok = false;
			list = tail;
			continue;
		}

		if(std::strcmp(key, "width") == 0) {
			ok = set_opt<float>(env, tup[1], get_float, [&](float v) { opts.set_width(v); }) && ok;
		}
		else if(std::strcmp(key, "miter_limit") == 0) {
			ok =
			    set_opt<float>(env, tup[1], get_float, [&](float v) { opts.set_miter_limit(v); }) &&
			    ok;
		}
		else if(std::strcmp(key, "start_cap") == 0) {
			ok = set_opt<BLStrokeCap>(
			         env, tup[1], parse_cap, [&](BLStrokeCap v) { opts.set_start_cap(v); }) &&
			     ok;
		}
		else if(std::strcmp(key, "end_cap") == 0) {
			ok = set_opt<BLStrokeCap>(
			         env, tup[1], parse_cap, [&](BLStrokeCap v) { opts.set_end_cap(v); }) &&
			     ok;
		}
		else if(std::strcmp(key, "join") == 0) {
			ok = set_opt<BLStrokeJoin>(
			         env, tup[1], parse_join, [&](BLStrokeJoin v) { opts.set_join(v); }) &&
			     ok;
		}
		else if(std::strcmp(key, "transform_order") == 0) {
			ok = set_opt<BLStrokeTransformOrder>(
			         env,
			         tup[1],
			         parse_transform_order,
			         [&](BLStrokeTransformOrder v) { opts.set_transform_order(v); }) &&
			     ok;
		}
		else {
			// Unknown key
		}

		list = tail;
	}

	if(ok)
		*out = opts;
	return ok;
}

static BLApproximationOptions default_approx_opts()
{
	return bl_default_approximation_options;
}

struct GeometryExtras {
	const Matrix2D* matrix;
	BLGeometryDirection dir;
};

static bool parse_geometry_extras(
    ErlNifEnv* env, int argc, const ERL_NIF_TERM argv[], int extras_start, GeometryExtras* extras)
{
	extras->matrix = nullptr;
	extras->dir = BL_GEOMETRY_DIRECTION_CW;

	// No extras provided, defaults remain
	if(argc == extras_start) {
		return true;
	}

	if(argc != extras_start + 2) {
		return false;
	}

	if(!parse_optional_matrix(env, argv[extras_start], &extras->matrix)) {
		return false;
	}

	if(!parse_geometry_direction(env, argv[extras_start + 1], &extras->dir)) {
		return false;
	}

	return true;
}

static std::vector<BLPoint> parse_point_list(ErlNifEnv* env, ERL_NIF_TERM list)
{
	std::vector<BLPoint> out;
	unsigned int len;
	if(!enif_get_list_length(env, list, &len)) {
		return out;
	}

	out.reserve(len);

	ERL_NIF_TERM head, tail = list;
	for(unsigned int i = 0; i < len; i++) {
		if(!enif_get_list_cell(env, tail, &head, &tail)) {
			break;
		}

		const ERL_NIF_TERM* tuple;
		int arity;
		double x, y;
		if(!enif_get_tuple(env, head, &arity, &tuple) || arity != 2 ||
		   !enif_get_double(env, tuple[0], &x) || !enif_get_double(env, tuple[1], &y)) {
			break;
		}

		out.emplace_back(x, y);
	}

	return out;
}
// -----------------------------------------------------------------------------
// 4) path_vertex_count(path) → integer
// -----------------------------------------------------------------------------

ERL_NIF_TERM path_vertex_count(ErlNifEnv* env, int argc, const ERL_NIF_TERM argv[])
{
	if(argc != 1) {
		return enif_make_badarg(env);
	}

	auto path = NifResource<Path>::get(env, argv[0]);
	if(path == nullptr) {
		return make_result_error(env, "invalid_path_resource");
	}

	return make_result_ok(env, enif_make_uint(env, path->value.view().vertex_count));
}

// -----------------------------------------------------------------------------
// 5) path_set_vertex_at(path, index, x, y)
// -----------------------------------------------------------------------------

ERL_NIF_TERM path_set_vertex_at(ErlNifEnv* env, int argc, const ERL_NIF_TERM argv[])
{
	if(argc != 4)
		return enif_make_badarg(env);

	unsigned idx;
	double x, y;

	auto path = NifResource<Path>::get(env, argv[0]);
	if(path == nullptr) {
		return make_result_error(env, "invalid_path_set_vertex_at_resource");
	}

	if(!enif_get_uint(env, argv[1], &idx) || !enif_get_double(env, argv[2], &x) ||
	   !enif_get_double(env, argv[3], &y)) {
		return make_result_error(env, "invalid_path_set_vertex_at_args");
	}

	BLPathView view = path->value.view();

	if(idx >= view.vertex_count)
		return make_result_error(env, "path_set_vertex_index_out_of_range");
	const BLPoint pt(x, y);
	BLResult r = path->value.set_vertex_at(idx, pt);

	if(r != BL_SUCCESS)
		return make_result_error(env, "path_set_vertex_failed");

	return enif_make_atom(env, "ok");
}

// path_shrink(path) -> :ok | {:error, reason}
ERL_NIF_TERM path_shrink(ErlNifEnv* env, int argc, const ERL_NIF_TERM argv[])
{
	if(argc != 1) {
		return enif_make_badarg(env);
	}

	auto path = NifResource<Path>::get(env, argv[0]);
	if(path == nullptr) {
		return make_result_error(env, "invalid_path_resource");
	}

	BLResult r = path->value.shrink();
	if(r != BL_SUCCESS)
		return make_result_error(env, "path_shrink_failed");

	return enif_make_atom(env, "ok");
}

ERL_NIF_TERM canvas_fill_path(ErlNifEnv* env, int argc, const ERL_NIF_TERM argv[])
{

	if(argc < 2) {
		return enif_make_badarg(env);
	}

	auto canvas = NifResource<Canvas>::get(env, argv[0]);
	if(canvas == nullptr) {
		return make_result_error(env, "fill_path_invalid_canvas");
	}

	auto path = NifResource<Path>::get(env, argv[1]);
	if(path == nullptr) {
		return make_result_error(env, "fill_path_invalid_path");
	}

	// optional style in argv[2], like the rest of your code
	if(argc == 3 && enif_is_list(env, argv[2])) {
		Style style;
		parse_style(env, argv, argc, 2, &style);
		canvas->ctx.save();
		style.apply(&canvas->ctx);
		BLResult r = canvas->ctx.fill_path(path->value);
		canvas->ctx.restore();

		if(r != BL_SUCCESS)
			return make_result_error(env, "fill_path_failed");

		return enif_make_atom(env, "ok");
	}
	else {
		BLResult r = canvas->ctx.fill_path(path->value);
		if(r != BL_SUCCESS)
			return make_result_error(env, "fill_path_failed");
		return enif_make_atom(env, "ok");
	}
}

ERL_NIF_TERM canvas_stroke_path(ErlNifEnv* env, int argc, const ERL_NIF_TERM argv[])
{

	if(argc < 2) {
		return enif_make_badarg(env);
	}

	auto canvas = NifResource<Canvas>::get(env, argv[0]);
	if(canvas == nullptr) {
		return make_result_error(env, "stroke_path_invalid_canvas");
	}

	auto path = NifResource<Path>::get(env, argv[1]);
	if(path == nullptr) {
		return make_result_error(env, "stroke_path_invalid_path");
	}

	// with style
	if(argc == 3 && enif_is_list(env, argv[2])) {
		Style style;
		// your existing helper
		parse_style(env, argv, argc, 2, &style);

		canvas->ctx.save();
		style.apply(&canvas->ctx);

		BLResult r = canvas->ctx.stroke_path(path->value);

		canvas->ctx.restore();

		if(r != BL_SUCCESS)
			return make_result_error(env, "stroke_path_failed");

		return enif_make_atom(env, "ok");
	}
	else {
		// no style → just stroke with whatever is currently set on the context
		BLResult r = canvas->ctx.stroke_path(path->value);
		if(r != BL_SUCCESS)
			return make_result_error(env, "stroke_path_failed");
		return enif_make_atom(env, "ok");
	}
}

ERL_NIF_TERM path_vertex_at(ErlNifEnv* env, int argc, const ERL_NIF_TERM argv[])
{
	if(argc != 2)
		return enif_make_badarg(env);

	unsigned idx = 0;
	auto path = NifResource<Path>::get(env, argv[0]);
	if(path == nullptr)
		return make_result_error(env, "path_vertex_at_invalid_path");

	if(!enif_get_uint(env, argv[1], &idx))
		return make_result_error(env, "path_vertex_at_invalid_index");

	BLPathView view = path->value.view();
	if(idx >= view.vertex_count)
		return make_result_error(env, "path_vertex_at_invalid_index");

	BLPathIterator it(view);
	size_t v_idx = 0;
	const char* cmd_name = nullptr;

	while(it.has_command()) {
		BLPathCmd cmd = it.command();
		size_t v_step = 0;

		switch(cmd) {
		case BL_PATH_CMD_MOVE:
			v_step = 1;
			cmd_name = "move_to";
			it.advance<BL_PATH_CMD_MOVE>();
			break;
		case BL_PATH_CMD_LINE:
			v_step = 1;
			cmd_name = "line_to";
			it.advance<BL_PATH_CMD_LINE>();
			break;
		case BL_PATH_CMD_QUAD:
			v_step = 2;
			cmd_name = "quad_to";
			it.advance<BL_PATH_CMD_QUAD>();
			break;
		case BL_PATH_CMD_CONIC:
			v_step = 2;
			cmd_name = "conic_to";
			it.advance<BL_PATH_CMD_CONIC>();
			break;
		case BL_PATH_CMD_CUBIC:
			v_step = 3;
			cmd_name = "cubic_to";
			it.advance<BL_PATH_CMD_CUBIC>();
			break;
		case BL_PATH_CMD_CLOSE:
			v_step = 0;
			it.advance<BL_PATH_CMD_CLOSE>();
			break;
		default:
			return make_result_error(env, "path_vertex_at_corrupt_command");
		}

		if(idx >= v_idx && idx < v_idx + v_step) {
			const BLPoint& pt = view.vertex_data[idx];
			return make_result_ok(env,
			                      enif_make_tuple3(env,
			                                       enif_make_atom(env, cmd_name),
			                                       enif_make_double(env, pt.x),
			                                       enif_make_double(env, pt.y)));
		}

		v_idx += v_step;
	}

	return make_result_error(env, "path_vertex_at_corrupt_command");
}

ERL_NIF_TERM path_debug_dump(ErlNifEnv* env, int argc, const ERL_NIF_TERM argv[])
{
	if(argc != 1)
		return enif_make_badarg(env);

	auto path = NifResource<Path>::get(env, argv[0]);
	if(path == nullptr)
		return make_result_error(env, "path_debug_dump_invalid_resource");

	BLPathView view = path->value.view();
	enif_fprintf(stderr,
	             "[path_debug_dump] vertex_count = %llu, control_data_size = %llu\n",
	             static_cast<unsigned long long>(view.vertex_count),
	             static_cast<unsigned long long>(view.control_data_size));

	BLPathIterator it(view);
	unsigned cmd_idx = 0;

	while(it.has_command() && cmd_idx < 200) {
		BLPathCmd cmd = it.command();

		switch(cmd) {
		case BL_PATH_CMD_MOVE:
			enif_fprintf(
			    stderr, "  [%3u] move_to  (%f, %f)\n", cmd_idx, it.vertex(0).x, it.vertex(0).y);
			it.advance<BL_PATH_CMD_MOVE>();
			break;

		case BL_PATH_CMD_LINE:
			enif_fprintf(
			    stderr, "  [%3u] line_to  (%f, %f)\n", cmd_idx, it.vertex(0).x, it.vertex(0).y);
			it.advance<BL_PATH_CMD_LINE>();
			break;

		case BL_PATH_CMD_QUAD:
			enif_fprintf(stderr,
			             "  [%3u] quad_to  (%f, %f) (%f, %f)\n",
			             cmd_idx,
			             it.vertex(0).x,
			             it.vertex(0).y,
			             it.vertex(1).x,
			             it.vertex(1).y);
			it.advance<BL_PATH_CMD_QUAD>();
			break;

		case BL_PATH_CMD_CONIC:
			enif_fprintf(stderr,
			             "  [%3u] conic_to (%f, %f) (%f, %f) w=%f\n",
			             cmd_idx,
			             it.vertex(0).x,
			             it.vertex(0).y,
			             it.vertex(1).x,
			             it.vertex(1).y,
			             it.weight());
			it.advance<BL_PATH_CMD_CONIC>();
			break;

		case BL_PATH_CMD_CUBIC:
			enif_fprintf(stderr,
			             "  [%3u] cubic_to (%f, %f) (%f, %f) (%f, %f)\n",
			             cmd_idx,
			             it.vertex(0).x,
			             it.vertex(0).y,
			             it.vertex(1).x,
			             it.vertex(1).y,
			             it.vertex(2).x,
			             it.vertex(2).y);
			it.advance<BL_PATH_CMD_CUBIC>();
			break;

		case BL_PATH_CMD_CLOSE:
			enif_fprintf(stderr, "  [%3u] close\n", cmd_idx);
			it.advance<BL_PATH_CMD_CLOSE>();
			break;

		default:
			enif_fprintf(stderr, "  [%3u] unknown cmd=%u\n", cmd_idx, static_cast<unsigned>(cmd));
			return make_result_error(env, "path_debug_dump_unknown_cmd");
		}

		++cmd_idx;
	}

	return enif_make_atom(env, "ok");
}

ERL_NIF_TERM path_move_to(ErlNifEnv* env, int argc, const ERL_NIF_TERM argv[])
{

	if(argc != 3)
		return enif_make_badarg(env);

	double x, y;

	auto path = NifResource<Path>::get(env, argv[0]);
	if(path == nullptr) {
		return make_result_error(env, "path_move_to_invalid_path");
	}

	if(!enif_get_double(env, argv[1], &x) || !enif_get_double(env, argv[2], &y)) {
		return make_result_error(env, "path_move_to_invalid_coords");
	}

	BLResult r = path->value.move_to(x, y);
	if(r != BL_SUCCESS)
		return make_result_error(env, "move_to_failed");

	return enif_make_atom(env, "ok");
}

ERL_NIF_TERM path_line_to(ErlNifEnv* env, int argc, const ERL_NIF_TERM argv[])
{

	if(argc != 3) {
		return enif_make_badarg(env);
	}

	double x, y;

	auto path = NifResource<Path>::get(env, argv[0]);
	if(path == nullptr) {
		return make_result_error(env, "path_line_to_invalid_path");
	}

	if(!enif_get_double(env, argv[1], &x) || !enif_get_double(env, argv[2], &y)) {
		return make_result_error(env, "path_line_to_invalid_coords");
	}

	BLResult r = path->value.line_to(x, y);
	if(r != BL_SUCCESS)
		return make_result_error(env, "path_line_to_failed");

	return enif_make_atom(env, "ok");
}

ERL_NIF_TERM path_arc_quadrant_to(ErlNifEnv* env, int argc, const ERL_NIF_TERM argv[])
{
	if(argc != 5) {
		return enif_make_badarg(env);
	}

	double x1, y1, x2, y2;

	auto path = NifResource<Path>::get(env, argv[0]);
	if(path == nullptr) {
		return make_result_error(env, "path_arc_quadrant_invalid_path");
	}

	if(!enif_get_double(env, argv[1], &x1) || !enif_get_double(env, argv[2], &y1) ||
	   !enif_get_double(env, argv[3], &x2) || !enif_get_double(env, argv[4], &y2)) {
		return make_result_error(env, "path_arc_quadrant_invalid_coord");
	}

	BLResult r = path->value.arc_quadrant_to(x1, y1, x2, y2);
	if(r != BL_SUCCESS)
		return make_result_error(env, "arc_quadrant_to_failed");

	return enif_make_atom(env, "ok");
}

ERL_NIF_TERM path_add_box(ErlNifEnv* env, int argc, const ERL_NIF_TERM argv[])
{
	if(argc != 5 && argc != 7) {
		return enif_make_badarg(env);
	}

	double x0, y0, x1, y1;
	auto path = NifResource<Path>::get(env, argv[0]);
	if(path == nullptr) {
		return make_result_error(env, "path_add_box_invalid_path");
	}

	if(!enif_get_double(env, argv[1], &x0) || !enif_get_double(env, argv[2], &y0) ||
	   !enif_get_double(env, argv[3], &x1) || !enif_get_double(env, argv[4], &y1)) {
		return make_result_error(env, "path_add_box_invalid_coords");
	}

	GeometryExtras extras;
	if(!parse_geometry_extras(env, argc, argv, 5, &extras)) {
		return make_result_error(env, "path_add_box_invalid_extras");
	}

	BLBox box(x0, y0, x1, y1);
	BLResult rc = extras.matrix
	                  ? path->value.add_geometry(
	                        BL_GEOMETRY_TYPE_BOX_D, &box, &extras.matrix->value, extras.dir)
	                  : path->value.add_box(box, extras.dir);

	if(rc != BL_SUCCESS)
		return make_result_error(env, "path_add_box_failed");

	return enif_make_atom(env, "ok");
}

ERL_NIF_TERM path_add_rect(ErlNifEnv* env, int argc, const ERL_NIF_TERM argv[])
{
	if(argc != 5 && argc != 7) {
		return enif_make_badarg(env);
	}

	double x, y, w, h;
	auto path = NifResource<Path>::get(env, argv[0]);
	if(path == nullptr) {
		return make_result_error(env, "path_add_rect_invalid_path");
	}

	if(!enif_get_double(env, argv[1], &x) || !enif_get_double(env, argv[2], &y) ||
	   !enif_get_double(env, argv[3], &w) || !enif_get_double(env, argv[4], &h)) {
		return make_result_error(env, "path_add_rect_invalid_coords");
	}

	GeometryExtras extras;
	if(!parse_geometry_extras(env, argc, argv, 5, &extras)) {
		return make_result_error(env, "path_add_rect_invalid_extras");
	}

	BLRect rect(x, y, w, h);
	BLResult rc = extras.matrix
	                  ? path->value.add_geometry(
	                        BL_GEOMETRY_TYPE_RECT_D, &rect, &extras.matrix->value, extras.dir)
	                  : path->value.add_rect(rect, extras.dir);

	if(rc != BL_SUCCESS)
		return make_result_error(env, "path_add_rect_failed");

	return enif_make_atom(env, "ok");
}

ERL_NIF_TERM path_add_circle(ErlNifEnv* env, int argc, const ERL_NIF_TERM argv[])
{
	if(argc != 4 && argc != 6) {
		return enif_make_badarg(env);
	}

	double cx, cy, r;

	auto path = NifResource<Path>::get(env, argv[0]);
	if(path == nullptr) {
		return make_result_error(env, "path_add_circle_invalid_path");
	}

	if(!enif_get_double(env, argv[1], &cx) || !enif_get_double(env, argv[2], &cy) ||
	   !enif_get_double(env, argv[3], &r)) {
		return make_result_error(env, "path_add_circle_invalid_coords");
	}

	GeometryExtras extras;
	if(!parse_geometry_extras(env, argc, argv, 4, &extras)) {
		return make_result_error(env, "path_add_circle_invalid_extras");
	}

	BLCircle c(cx, cy, r);

	BLResult rc = extras.matrix ? path->value.add_circle(c, extras.matrix->value, extras.dir)
	                            : path->value.add_circle(c, extras.dir);
	if(rc != BL_SUCCESS)
		return make_result_error(env, "add_circle_failed");

	return enif_make_atom(env, "ok");
}

ERL_NIF_TERM path_add_ellipse(ErlNifEnv* env, int argc, const ERL_NIF_TERM argv[])
{
	if(argc != 5 && argc != 7) {
		return enif_make_badarg(env);
	}

	double cx, cy, rx, ry;
	auto path = NifResource<Path>::get(env, argv[0]);
	if(path == nullptr) {
		return make_result_error(env, "path_add_ellipse_invalid_path");
	}

	if(!enif_get_double(env, argv[1], &cx) || !enif_get_double(env, argv[2], &cy) ||
	   !enif_get_double(env, argv[3], &rx) || !enif_get_double(env, argv[4], &ry)) {
		return make_result_error(env, "path_add_ellipse_invalid_coords");
	}

	GeometryExtras extras;
	if(!parse_geometry_extras(env, argc, argv, 5, &extras)) {
		return make_result_error(env, "path_add_ellipse_invalid_extras");
	}

	BLEllipse ellipse(cx, cy, rx, ry);
	BLResult rc = extras.matrix ? path->value.add_ellipse(ellipse, extras.matrix->value, extras.dir)
	                            : path->value.add_ellipse(ellipse, extras.dir);

	if(rc != BL_SUCCESS)
		return make_result_error(env, "path_add_ellipse_failed");

	return enif_make_atom(env, "ok");
}

ERL_NIF_TERM path_add_round_rect(ErlNifEnv* env, int argc, const ERL_NIF_TERM argv[])
{
	if(argc != 7 && argc != 9) {
		return enif_make_badarg(env);
	}

	double x, y, w, h, rx, ry;
	auto path = NifResource<Path>::get(env, argv[0]);
	if(path == nullptr) {
		return make_result_error(env, "path_add_round_rect_invalid_path");
	}

	if(!enif_get_double(env, argv[1], &x) || !enif_get_double(env, argv[2], &y) ||
	   !enif_get_double(env, argv[3], &w) || !enif_get_double(env, argv[4], &h) ||
	   !enif_get_double(env, argv[5], &rx) || !enif_get_double(env, argv[6], &ry)) {
		return make_result_error(env, "path_add_round_rect_invalid_coords");
	}

	GeometryExtras extras;
	if(!parse_geometry_extras(env, argc, argv, 7, &extras)) {
		return make_result_error(env, "path_add_round_rect_invalid_extras");
	}

	BLRoundRect rr(x, y, w, h, rx, ry);
	BLResult rc = extras.matrix ? path->value.add_round_rect(rr, extras.matrix->value, extras.dir)
	                            : path->value.add_round_rect(rr, extras.dir);

	if(rc != BL_SUCCESS)
		return make_result_error(env, "path_add_round_rect_failed");

	return enif_make_atom(env, "ok");
}

ERL_NIF_TERM path_add_arc(ErlNifEnv* env, int argc, const ERL_NIF_TERM argv[])
{
	if(argc != 7 && argc != 9) {
		return enif_make_badarg(env);
	}

	double cx, cy, rx, ry, start, sweep;
	auto path = NifResource<Path>::get(env, argv[0]);
	if(path == nullptr) {
		return make_result_error(env, "path_add_arc_invalid_path");
	}

	if(!enif_get_double(env, argv[1], &cx) || !enif_get_double(env, argv[2], &cy) ||
	   !enif_get_double(env, argv[3], &rx) || !enif_get_double(env, argv[4], &ry) ||
	   !enif_get_double(env, argv[5], &start) || !enif_get_double(env, argv[6], &sweep)) {
		return make_result_error(env, "path_add_arc_invalid_coords");
	}

	GeometryExtras extras;
	if(!parse_geometry_extras(env, argc, argv, 7, &extras)) {
		return make_result_error(env, "path_add_arc_invalid_extras");
	}

	BLArc arc(cx, cy, rx, ry, start, sweep);
	BLResult rc = extras.matrix ? path->value.add_arc(arc, extras.matrix->value, extras.dir)
	                            : path->value.add_arc(arc, extras.dir);

	if(rc != BL_SUCCESS)
		return make_result_error(env, "path_add_arc_failed");

	return enif_make_atom(env, "ok");
}

ERL_NIF_TERM path_add_chord(ErlNifEnv* env, int argc, const ERL_NIF_TERM argv[])
{
	if(argc != 7 && argc != 9) {
		return enif_make_badarg(env);
	}

	double cx, cy, rx, ry, start, sweep;
	auto path = NifResource<Path>::get(env, argv[0]);
	if(path == nullptr) {
		return make_result_error(env, "path_add_chord_invalid_path");
	}

	if(!enif_get_double(env, argv[1], &cx) || !enif_get_double(env, argv[2], &cy) ||
	   !enif_get_double(env, argv[3], &rx) || !enif_get_double(env, argv[4], &ry) ||
	   !enif_get_double(env, argv[5], &start) || !enif_get_double(env, argv[6], &sweep)) {
		return make_result_error(env, "path_add_chord_invalid_coords");
	}

	GeometryExtras extras;
	if(!parse_geometry_extras(env, argc, argv, 7, &extras)) {
		return make_result_error(env, "path_add_chord_invalid_extras");
	}

	BLArc chord(cx, cy, rx, ry, start, sweep);
	BLResult rc = extras.matrix ? path->value.add_chord(chord, extras.matrix->value, extras.dir)
	                            : path->value.add_chord(chord, extras.dir);

	if(rc != BL_SUCCESS)
		return make_result_error(env, "path_add_chord_failed");

	return enif_make_atom(env, "ok");
}

ERL_NIF_TERM path_add_line(ErlNifEnv* env, int argc, const ERL_NIF_TERM argv[])
{
	if(argc != 5 && argc != 7) {
		return enif_make_badarg(env);
	}

	double x0, y0, x1, y1;
	auto path = NifResource<Path>::get(env, argv[0]);
	if(path == nullptr) {
		return make_result_error(env, "path_add_line_invalid_path");
	}

	if(!enif_get_double(env, argv[1], &x0) || !enif_get_double(env, argv[2], &y0) ||
	   !enif_get_double(env, argv[3], &x1) || !enif_get_double(env, argv[4], &y1)) {
		return make_result_error(env, "path_add_line_invalid_coords");
	}

	GeometryExtras extras;
	if(!parse_geometry_extras(env, argc, argv, 5, &extras)) {
		return make_result_error(env, "path_add_line_invalid_extras");
	}

	BLLine line(x0, y0, x1, y1);
	BLResult rc = extras.matrix ? path->value.add_line(line, extras.matrix->value, extras.dir)
	                            : path->value.add_line(line, extras.dir);

	if(rc != BL_SUCCESS)
		return make_result_error(env, "path_add_line_failed");

	return enif_make_atom(env, "ok");
}

ERL_NIF_TERM path_add_triangle(ErlNifEnv* env, int argc, const ERL_NIF_TERM argv[])
{
	if(argc != 7 && argc != 9) {
		return enif_make_badarg(env);
	}

	double x0, y0, x1, y1, x2, y2;
	auto path = NifResource<Path>::get(env, argv[0]);
	if(path == nullptr) {
		return make_result_error(env, "path_add_triangle_invalid_path");
	}

	if(!enif_get_double(env, argv[1], &x0) || !enif_get_double(env, argv[2], &y0) ||
	   !enif_get_double(env, argv[3], &x1) || !enif_get_double(env, argv[4], &y1) ||
	   !enif_get_double(env, argv[5], &x2) || !enif_get_double(env, argv[6], &y2)) {
		return make_result_error(env, "path_add_triangle_invalid_coords");
	}

	GeometryExtras extras;
	if(!parse_geometry_extras(env, argc, argv, 7, &extras)) {
		return make_result_error(env, "path_add_triangle_invalid_extras");
	}

	BLTriangle tri(x0, y0, x1, y1, x2, y2);
	BLResult rc = extras.matrix ? path->value.add_triangle(tri, extras.matrix->value, extras.dir)
	                            : path->value.add_triangle(tri, extras.dir);

	if(rc != BL_SUCCESS)
		return make_result_error(env, "path_add_triangle_failed");

	return enif_make_atom(env, "ok");
}

ERL_NIF_TERM path_add_polyline(ErlNifEnv* env, int argc, const ERL_NIF_TERM argv[])
{
	if(argc != 2 && argc != 4) {
		return enif_make_badarg(env);
	}

	auto path = NifResource<Path>::get(env, argv[0]);
	if(path == nullptr) {
		return make_result_error(env, "path_add_polyline_invalid_path");
	}

	auto points = parse_point_list(env, argv[1]);

	GeometryExtras extras;
	if(!parse_geometry_extras(env, argc, argv, 2, &extras)) {
		return make_result_error(env, "path_add_polyline_invalid_extras");
	}

	BLSpan<const BLPoint> path_span{points.data(), points.size()};

	BLResult rc = extras.matrix
	                  ? path->value.add_polyline(path_span, extras.matrix->value, extras.dir)
	                  : path->value.add_polyline(path_span, extras.dir);

	if(rc != BL_SUCCESS)
		return make_result_error(env, "path_add_polyline_failed");

	return enif_make_atom(env, "ok");
}

ERL_NIF_TERM path_add_polygon(ErlNifEnv* env, int argc, const ERL_NIF_TERM argv[])
{
	if(argc != 2 && argc != 4) {
		return enif_make_badarg(env);
	}

	auto path = NifResource<Path>::get(env, argv[0]);
	if(path == nullptr) {
		return make_result_error(env, "path_add_polygon_invalid_path");
	}

	auto points = parse_point_list(env, argv[1]);

	GeometryExtras extras;
	if(!parse_geometry_extras(env, argc, argv, 2, &extras)) {
		return make_result_error(env, "path_add_polygon_invalid_extras");
	}

	BLSpan<const BLPoint> path_span{._data=points.data(), ._size=points.size()};

	BLResult rc = extras.matrix
	                  ? path->value.add_polygon(path_span, extras.matrix->value, extras.dir)
	                  : path->value.add_polygon(path_span, extras.dir);

	if(rc != BL_SUCCESS)
		return make_result_error(env, "path_add_polygon_failed");

	return enif_make_atom(env, "ok");
}

ERL_NIF_TERM path_close(ErlNifEnv* env, int argc, const ERL_NIF_TERM argv[])
{

	if(argc != 1) {
		return enif_make_badarg(env);
	}

	auto path = NifResource<Path>::get(env, argv[0]);
	if(path == nullptr) {
		return make_result_error(env, "path_close_invalid_path");
	}

	BLResult r = path->value.close();
	if(r != BL_SUCCESS)
		return make_result_error(env, "close_failed");

	return enif_make_atom(env, "ok");
}

// path_quad_to(PathRes, x1, y1, x2, y2)
ERL_NIF_TERM path_quad_to(ErlNifEnv* env, int argc, const ERL_NIF_TERM argv[])
{
	if(argc != 5) {
		return enif_make_badarg(env);
	}

	double x1, y1, x2, y2;

	auto path = NifResource<Path>::get(env, argv[0]);
	if(path == nullptr) {
		return make_result_error(env, "path_quad_to_invalid_path");
	}

	if(!enif_get_double(env, argv[1], &x1) || !enif_get_double(env, argv[2], &y1) ||
	   !enif_get_double(env, argv[3], &x2) || !enif_get_double(env, argv[4], &y2)) {
		return make_result_error(env, "path_quad_to_invalid_args");
	}

	BLResult r = path->value.quad_to(x1, y1, x2, y2);
	if(r != BL_SUCCESS)
		return make_result_error(env, "quad_to_failed");

	return enif_make_atom(env, "ok");
}

// -----------------------------------------------------------------------------
// conic_to(path, x1, y1, x2, y2, w)
// -----------------------------------------------------------------------------
ERL_NIF_TERM path_conic_to(ErlNifEnv* env, int argc, const ERL_NIF_TERM argv[])
{

	if(argc != 6)
		return enif_make_badarg(env);

	auto path = NifResource<Path>::get(env, argv[0]);
	if(path == nullptr) {
		return make_result_error(env, "conic_to_args_invalid_path");
	}

	double x1, y1, x2, y2, w;

	if(!enif_get_double(env, argv[1], &x1) || !enif_get_double(env, argv[2], &y1) ||
	   !enif_get_double(env, argv[3], &x2) || !enif_get_double(env, argv[4], &y2) ||
	   !enif_get_double(env, argv[5], &w)) {
		return make_result_error(env, "invalid_conic_to_args");
	}

	BLResult r = path->value.conic_to(x1, y1, x2, y2, w);
	if(r != BL_SUCCESS)
		return make_result_error(env, "conic_to_failed");

	return enif_make_atom(env, "ok");
}

// -----------------------------------------------------------------------------
// smooth_quad_to(path, x2, y2)
// -----------------------------------------------------------------------------
ERL_NIF_TERM path_smooth_quad_to(ErlNifEnv* env, int argc, const ERL_NIF_TERM argv[])
{

	if(argc != 3)
		return enif_make_badarg(env);

	auto path = NifResource<Path>::get(env, argv[0]);
	if(path == nullptr) {
		return make_result_error(env, "path_smooth_quad_to_invalid_path");
	}
	double x2, y2;

	if(!enif_get_double(env, argv[1], &x2) || !enif_get_double(env, argv[2], &y2)) {
		return make_result_error(env, "invalid_smooth_quad_to_args");
	}

	BLResult r = path->value.smooth_quad_to(x2, y2);
	if(r != BL_SUCCESS)
		return make_result_error(env, "smooth_quad_to_failed");

	return enif_make_atom(env, "ok");
}

// -----------------------------------------------------------------------------
// smooth_cubic_to(path, x2, y2, x3, y3)
// -----------------------------------------------------------------------------
ERL_NIF_TERM path_smooth_cubic_to(ErlNifEnv* env, int argc, const ERL_NIF_TERM argv[])
{

	if(argc != 5)
		return enif_make_badarg(env);

	auto path = NifResource<Path>::get(env, argv[0]);
	if(path == nullptr) {
		return make_result_error(env, "invalid_smooth_cubic_to_path");
	}
	double x2, y2, x3, y3;

	if(!enif_get_double(env, argv[1], &x2) || !enif_get_double(env, argv[2], &y2) ||
	   !enif_get_double(env, argv[3], &x3) || !enif_get_double(env, argv[4], &y3)) {
		return make_result_error(env, "invalid_smooth_cubic_to_args");
	}

	BLResult r = path->value.smooth_cubic_to(x2, y2, x3, y3);
	if(r != BL_SUCCESS)
		return make_result_error(env, "smooth_cubic_to_failed");

	return enif_make_atom(env, "ok");
}

// -----------------------------------------------------------------------------
// arc_to(path, cx, cy, rx, ry, start, sweep, force_move_to)
// -----------------------------------------------------------------------------
ERL_NIF_TERM path_arc_to(ErlNifEnv* env, int argc, const ERL_NIF_TERM argv[])
{

	if(argc != 8)
		return enif_make_badarg(env);

	auto path = NifResource<Path>::get(env, argv[0]);
	if(path == nullptr) {
		return make_result_error(env, "invalid_arc_to_path");
	}

	double cx, cy, rx, ry, start, sweep;
	bool forceMove = false;

	if(!enif_get_double(env, argv[1], &cx) || !enif_get_double(env, argv[2], &cy) ||
	   !enif_get_double(env, argv[3], &rx) || !enif_get_double(env, argv[4], &ry) ||
	   !enif_get_double(env, argv[5], &start) || !enif_get_double(env, argv[6], &sweep)) {
		return make_result_error(env, "invalid_arc_to_args");
	}

	ERL_NIF_TERM t_true = enif_make_atom(env, "true");
	ERL_NIF_TERM t_false = enif_make_atom(env, "false");

	if(enif_is_identical(argv[7], t_true))
		forceMove = true;
	else if(enif_is_identical(argv[7], t_false))
		forceMove = false;
	else
		return make_result_error(env, "invalid_arc_to_force_flag");

	BLResult r = path->value.arc_to(cx, cy, rx, ry, start, sweep, forceMove);
	if(r != BL_SUCCESS)
		return make_result_error(env, "arc_to_failed");

	return enif_make_atom(env, "ok");
}

// -----------------------------------------------------------------------------
// elliptic_arc_to(path, rx, ry, xAxisRotation, large_arc_flag, sweep_flag, x1, y1)
// SVG-style endpoint-based elliptical arc.
// -----------------------------------------------------------------------------
ERL_NIF_TERM path_elliptic_arc_to(ErlNifEnv* env, int argc, const ERL_NIF_TERM argv[])
{
	if(argc != 8)
		return enif_make_badarg(env);

	auto path = NifResource<Path>::get(env, argv[0]);
	if(path == nullptr) {
		return make_result_error(env, "invalid_eliptic_arc_to_path");
	}

	double rx, ry, xAxisRotation, x1, y1;
	bool largeArcFlag = false;
	bool sweepFlag = false;

	if(!enif_get_double(env, argv[1], &rx) || !enif_get_double(env, argv[2], &ry) ||
	   !enif_get_double(env, argv[3], &xAxisRotation) || !enif_get_double(env, argv[6], &x1) ||
	   !enif_get_double(env, argv[7], &y1)) {
		return make_result_error(env, "invalid_elliptic_arc_to_args");
	}

	ERL_NIF_TERM t_true = enif_make_atom(env, "true");
	ERL_NIF_TERM t_false = enif_make_atom(env, "false");

	if(enif_is_identical(argv[4], t_true))
		largeArcFlag = true;
	else if(enif_is_identical(argv[4], t_false))
		largeArcFlag = false;
	else
		return make_result_error(env, "invalid_elliptic_large_arc_flag");

	if(enif_is_identical(argv[5], t_true))
		sweepFlag = true;
	else if(enif_is_identical(argv[5], t_false))
		sweepFlag = false;
	else
		return make_result_error(env, "invalid_elliptic_sweep_flag");

	BLResult r =
	    path->value.elliptic_arc_to(rx, ry, xAxisRotation, largeArcFlag, sweepFlag, x1, y1);

	if(r != BL_SUCCESS)
		return make_result_error(env, "elliptic_arc_to_failed");

	return enif_make_atom(env, "ok");
}

// path_cubic_to(PathRes, x1, y1, x2, y2, x3, y3)
ERL_NIF_TERM path_cubic_to(ErlNifEnv* env, int argc, const ERL_NIF_TERM argv[])
{

	if(argc != 7) {
		return enif_make_badarg(env);
	}

	auto path = NifResource<Path>::get(env, argv[0]);
	if(path == nullptr) {
		return make_result_error(env, "invalid_cubic_to_path");
	}
	double x1, y1, x2, y2, x3, y3;

	if(!enif_get_double(env, argv[1], &x1) || !enif_get_double(env, argv[2], &y1) ||
	   !enif_get_double(env, argv[3], &x2) || !enif_get_double(env, argv[4], &y2) ||
	   !enif_get_double(env, argv[5], &x3) || !enif_get_double(env, argv[6], &y3)) {
		return make_result_error(env, "path_cubic_to_invalid_args");
	}

	BLResult r = path->value.cubic_to(x1, y1, x2, y2, x3, y3);
	if(r != BL_SUCCESS)
		return make_result_error(env, "cubic_to_failed");

	return enif_make_atom(env, "ok");
}

// path_hit_test(PathRes, x, y)
// path_hit_test(PathRes, x, y, FillRule)
ERL_NIF_TERM path_hit_test(ErlNifEnv* env, int argc, const ERL_NIF_TERM argv[])
{

	if(argc < 3) {
		return enif_make_badarg(env);
	}

	auto path = NifResource<Path>::get(env, argv[0]);
	if(path == nullptr) {
		return make_result_error(env, "invalid_path_hit_test_path");
	}
	double x, y;

	if(!enif_get_double(env, argv[1], &x) || !enif_get_double(env, argv[2], &y)) {
		return make_result_error(env, "path_hit_test_invalid_args");
	}

	BLFillRule fill_rule = BL_FILL_RULE_NON_ZERO;

	if(argc == 4) {
		char rule_atom[32];
		if(!enif_get_atom(env, argv[3], rule_atom, sizeof(rule_atom), ERL_NIF_UTF8)) {
			return make_result_error(env, "path_hit_test_invalid_fill_rule_atom");
		}

		if(std::strcmp(rule_atom, "non_zero") == 0 || std::strcmp(rule_atom, "nonzero") == 0) {
			fill_rule = BL_FILL_RULE_NON_ZERO;
		}
		else if(std::strcmp(rule_atom, "even_odd") == 0 || std::strcmp(rule_atom, "evenodd") == 0) {
			fill_rule = BL_FILL_RULE_EVEN_ODD;
		}
		else {
			return make_result_error(env, "invalid_fill_rule");
		}
	}

	BLHitTest ht = path->value.hit_test(BLPoint(x, y), fill_rule);

	ERL_NIF_TERM res_atom;
	switch(ht) {
	case BL_HIT_TEST_IN:
		res_atom = enif_make_atom(env, "in");
		break;
	case BL_HIT_TEST_PART:
		res_atom = enif_make_atom(env, "part");
		break;
	case BL_HIT_TEST_OUT:
		res_atom = enif_make_atom(env, "out");
		break;
	case BL_HIT_TEST_INVALID:
	default:
		res_atom = enif_make_atom(env, "invalid");
		break;
	}

	return make_result_ok(env, res_atom);
}

ERL_NIF_TERM path_clear(ErlNifEnv* env, int argc, const ERL_NIF_TERM argv[])
{
	if(argc != 1) {
		return enif_make_badarg(env);
	}

	auto path = NifResource<Path>::get(env, argv[0]);
	if(path == nullptr) {
		return make_result_error(env, "path_clear_invalid_path");
	}

	path->value.clear();
	return enif_make_atom(env, "ok");
}

ERL_NIF_TERM path_equals(ErlNifEnv* env, int argc, const ERL_NIF_TERM argv[])
{
	if(argc != 2) {
		return enif_make_badarg(env);
	}

	auto a = NifResource<Path>::get(env, argv[0]);
	auto b = NifResource<Path>::get(env, argv[1]);
	if(a == nullptr || b == nullptr) {
		return make_result_error(env, "path_equals_invalid_path");
	}

	bool eq = a->value.equals(b->value);
	return eq ? enif_make_atom(env, "true") : enif_make_atom(env, "false");
}

static bool parse_single_fit_flag(ErlNifEnv* env, ERL_NIF_TERM term, BLPathFitFlags* flag_out)
{
	char buf[32];
	if(!enif_get_atom(env, term, buf, sizeof(buf), ERL_NIF_UTF8))
		return false;

	std::string_view sv(buf);

	// Scaling policy
	if(sv == "fill") {
		*flag_out = BL_PATH_FIT_SCALE_FILL;
		return true;
	}
	if(sv == "contain") {
		*flag_out = BL_PATH_FIT_SCALE_CONTAIN;
		return true;
	}
	if(sv == "cover") {
		*flag_out = BL_PATH_FIT_SCALE_COVER;
		return true;
	}
	if(sv == "scale_down") {
		*flag_out =
		    static_cast<BLPathFitFlags>(BL_PATH_FIT_SCALE_CONTAIN | BL_PATH_FIT_SHRINK_ONLY);
		return true;
	}

	// Horizontal alignment
	if(sv == "align_x_mid") {
		*flag_out = BL_PATH_FIT_ALIGN_X_MID;
		return true;
	}
	if(sv == "align_x_min") {
		*flag_out = BL_PATH_FIT_ALIGN_X_MIN;
		return true;
	}
	if(sv == "align_x_max") {
		*flag_out = BL_PATH_FIT_ALIGN_X_MAX;
		return true;
	}

	// Vertical alignment
	if(sv == "align_y_mid") {
		*flag_out = BL_PATH_FIT_ALIGN_Y_MID;
		return true;
	}
	if(sv == "align_y_min") {
		*flag_out = BL_PATH_FIT_ALIGN_Y_MIN;
		return true;
	}
	if(sv == "align_y_max") {
		*flag_out = BL_PATH_FIT_ALIGN_Y_MAX;
		return true;
	}

	// Modifier
	if(sv == "shrink_only") {
		*flag_out = BL_PATH_FIT_SHRINK_ONLY;
		return true;
	}

	return false;
}

static bool parse_path_fit_flags(ErlNifEnv* env, ERL_NIF_TERM term, BLPathFitFlags* out)
{
	if(enif_is_atom(env, term)) {
		return parse_single_fit_flag(env, term, out);
	}

	if(enif_is_list(env, term)) {
		uint32_t combined = BL_PATH_FIT_NO_FLAGS;
		ERL_NIF_TERM list = term, head, tail;

		while(enif_get_list_cell(env, list, &head, &tail)) {
			BLPathFitFlags single = BL_PATH_FIT_NO_FLAGS;
			if(!parse_single_fit_flag(env, head, &single))
				return false;
			combined |= static_cast<uint32_t>(single);
			list = tail;
		}

		*out = static_cast<BLPathFitFlags>(combined);
		return true;
	}

	return false;
}

ERL_NIF_TERM path_fit_to(ErlNifEnv* env, int argc, const ERL_NIF_TERM argv[])
{
	if(argc != 2 && argc != 3) {
		return enif_make_badarg(env);
	}

	auto path = NifResource<Path>::get(env, argv[0]);
	if(path == nullptr) {
		return make_result_error(env, "invalid_fit_to_path");
	}

	const ERL_NIF_TERM* rect_tpl;
	int arity;
	if(!enif_get_tuple(env, argv[1], &arity, &rect_tpl) || arity != 4) {
		return make_result_error(env, "invalid_path_fit_to_rectangle");
	}

	double x, y, w, h;
	if(!enif_get_double(env, rect_tpl[0], &x) || !enif_get_double(env, rect_tpl[1], &y) ||
	   !enif_get_double(env, rect_tpl[2], &w) || !enif_get_double(env, rect_tpl[3], &h)) {
		return make_result_error(env, "path_fit_to_invalid_rectangle");
	}

	BLPathFitFlags fit_flags = BL_PATH_FIT_SCALE_CONTAIN;
	if(argc == 3 && !parse_path_fit_flags(env, argv[2], &fit_flags)) {
		return make_result_error(env, "path_fit_to_invalid_fit_flags");
	}

	BLRect rect(x, y, w, h);
	BLResult r = path->value.fit_to(rect, fit_flags);

	if(r != BL_SUCCESS)
		return make_result_error(env, "path_fit_to_failed");

	return enif_make_atom(env, "ok");
}

// path_add_path(dst, src)
ERL_NIF_TERM path_add_path(ErlNifEnv* env, int argc, const ERL_NIF_TERM argv[])
{
	if(argc != 2)
		return enif_make_badarg(env);

	auto dst = NifResource<Path>::get(env, argv[0]);
	auto src = NifResource<Path>::get(env, argv[1]);
	if(dst == nullptr || src == nullptr) {
		return make_result_error(env, "invalid_add_path_resources");
	}

	BLResult r = dst->value.add_path(src->value);
	if(r != BL_SUCCESS)
		return make_result_error(env, "add_path_failed");

	return enif_make_atom(env, "ok");
}

// -----------------------------------------------------------------------------
// join_path(dst_path, src_path)
// Appends `src_path` onto `dst_path` without an initial MoveTo when `dst_path`
// is not closed, preserving continuous stroke joins.
// -----------------------------------------------------------------------------
ERL_NIF_TERM path_join_path(ErlNifEnv* env, int argc, const ERL_NIF_TERM argv[])
{
	if(argc != 2)
		return enif_make_badarg(env);

	auto dst = NifResource<Path>::get(env, argv[0]);
	if(dst == nullptr)
		return make_result_error(env, "join_path_invalid_dst_path");

	auto src = NifResource<Path>::get(env, argv[1]);
	if(src == nullptr)
		return make_result_error(env, "join_path_invalid_src_path");

	BLResult r = dst->value.join_path(src->value);
	if(r != BL_SUCCESS)
		return make_result_error(env, "path_join_path_failed");

	return enif_make_atom(env, "ok");
}

// path_add_path_transform(dst, src, matrix)
ERL_NIF_TERM path_add_path_transform(ErlNifEnv* env, int argc, const ERL_NIF_TERM argv[])
{

	if(argc != 3)
		return enif_make_badarg(env);

	auto dst = NifResource<Path>::get(env, argv[0]);
	auto src = NifResource<Path>::get(env, argv[1]);
	auto m = NifResource<Matrix2D>::get(env, argv[2]);

	if(dst == nullptr || src == nullptr || m == nullptr) {
		return make_result_error(env, "invalid_add_path_transform_resources");
	}

	BLResult r = dst->value.add_path(src->value, m->value);
	if(r != BL_SUCCESS)
		return make_result_error(env, "add_path_transform_failed");

	return enif_make_atom(env, "ok");
}

// path_translate(path, dx, dy)
ERL_NIF_TERM path_translate(ErlNifEnv* env, int argc, const ERL_NIF_TERM argv[])
{
	if(argc != 3)
		return enif_make_badarg(env);

	auto path = NifResource<Path>::get(env, argv[0]);
	if(path == nullptr) {
		return make_result_error(env, "invalid_path_translate_resource");
	}

	double dx, dy;
	if(!enif_get_double(env, argv[1], &dx) || !enif_get_double(env, argv[2], &dy)) {
		return make_result_error(env, "path_translate_invalid_args");
	}

	BLResult r = path->value.translate(BLPoint(dx, dy));

	if(r != BL_SUCCESS)
		return make_result_error(env, "path_translate_failed");

	return enif_make_atom(env, "ok");
}

// path_transform(path, matrix)
ERL_NIF_TERM path_transform(ErlNifEnv* env, int argc, const ERL_NIF_TERM argv[])
{
	if(argc != 2)
		return enif_make_badarg(env);

	auto path = NifResource<Path>::get(env, argv[0]);
	if(path == nullptr) {
		return make_result_error(env, "invalid_path_transform_resource");
	}

	const Matrix2D* matrix = nullptr;

	matrix = NifResource<Matrix2D>::get(env, argv[1]);

	if(matrix == nullptr) {
		return make_result_error(env, "path_transform_invalid_matrix");
	}

	BLResult r = path->value.transform(matrix->value);

	if(r != BL_SUCCESS)
		return make_result_error(env, "path_transform_failed");

	return enif_make_atom(env, "ok");
}

// path_add_stroked_path(dst, src, stroke_opts)
ERL_NIF_TERM path_add_stroked_path(ErlNifEnv* env, int argc, const ERL_NIF_TERM argv[])
{
	if(argc > 3)
		return enif_make_badarg(env);

	auto dst = NifResource<Path>::get(env, argv[0]);
	auto src = NifResource<Path>::get(env, argv[1]);
	if(dst == nullptr || src == nullptr) {
		return make_result_error(env, "invalid_add_stroked_path_resources");
	}

	BLStrokeOptions stroke_opts = default_stroke_opts();
	BLApproximationOptions approx_opts = default_approx_opts();

	if(argc == 3) {
		if(!parse_stroke_options(env, argv[2], &stroke_opts)) {
			return make_result_error(env, "add_stroked_path_invalid_stroke_opts");
		}
	}

	BLResult r;

	r = dst->value.add_stroked_path(src->value, stroke_opts, approx_opts);

	if(r != BL_SUCCESS)
		return make_result_error(env, "add_stroked_path_failed");

	return enif_make_atom(env, "ok");
}
