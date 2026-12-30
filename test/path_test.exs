defmodule Blendend.PathTest do
  use ExUnit.Case, async: true
  alias Blendend.Path

  test "vertex count and closed path" do
    p =
      Path.new!()
      |> Path.move_to!(10, 10)
      |> Path.line_to!(60, 10)
      |> Path.line_to!(60, 40)
      |> Path.line_to!(10, 40)
      |> Path.close!()

    assert Path.vertex_count!(p) == 4
    assert Path.hit_test(p, 20, 20) == :in
    assert Path.hit_test(p, 5, 5) == :out
  end

  test "add_path merges vertices" do
    a =
      Path.new!()
      |> Path.add_circle!(30, 30, 10)

    b =
      Path.new!()
      |> Path.move_to!(10, 10)
      |> Path.line_to!(15, 10)
      |> Path.close!()

    count = Path.vertex_count!(a)
    a2 = Path.add_path!(a, b)
    assert Path.vertex_count!(a2) == count + Path.vertex_count!(b)
  end

  describe "Path.vertex_at/2 and Path.debug_dump/1 with unified path buffer" do
    test "returns accurate command and coordinates for every vertex index" do
      p =
        Path.new!()
        |> Path.move_to!(10, 20)
        |> Path.line_to!(30, 40)
        |> Path.quad_to!(50, 60, 70, 80)
        |> Path.conic_to!(90, 100, 110, 120, 0.707)
        |> Path.cubic_to!(130, 140, 150, 160, 170, 180)
        |> Path.close!()

      # 1 + 1 + 2 + 2 + 3 = 9 vertices (`close` adds 0 vertices)
      assert Path.vertex_count!(p) == 9

      assert {:ok, {:move_to, 10.0, 20.0}} = Path.vertex_at(p, 0)
      assert {:ok, {:line_to, 30.0, 40.0}} = Path.vertex_at(p, 1)

      # Both control point (idx 2) and end point (idx 3) report :quad_to
      assert {:ok, {:quad_to, 50.0, 60.0}} = Path.vertex_at(p, 2)
      assert {:ok, {:quad_to, 70.0, 80.0}} = Path.vertex_at(p, 3)

      # Both control point (idx 4) and end point (idx 5) report :conic_to (skipping 4-byte weight)
      assert {:ok, {:conic_to, 90.0, 100.0}} = Path.vertex_at(p, 4)
      assert {:ok, {:conic_to, 110.0, 120.0}} = Path.vertex_at(p, 5)

      # All three cubic points (idx 6, 7, 8) report :cubic_to
      assert {:ok, {:cubic_to, 130.0, 140.0}} = Path.vertex_at(p, 6)
      assert {:ok, {:cubic_to, 150.0, 160.0}} = Path.vertex_at(p, 7)
      assert {:ok, {:cubic_to, 170.0, 180.0}} = Path.vertex_at(p, 8)

      # Out-of-bounds index returns error
      assert {:error, _} = Path.vertex_at(p, 9)
    end

    test "debug_dump succeeds on paths with mixed commands and conic weights" do
      p =
        Path.new!()
        |> Path.move_to!(0, 0)
        |> Path.conic_to!(10, 20, 30, 0, 0.5)
        |> Path.close!()

      assert :ok = Path.debug_dump(p)
    end
  end
end
