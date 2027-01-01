defmodule Blendend.PathOnPathTest do
  use ExUnit.Case, async: true

  alias Blendend.{Path, PathOnPath}

  describe "PathOnPath" do
    test "creates a spine, warps source path onto destination path, and resets" do
      {:ok, empty_pop} = PathOnPath.new()
      assert PathOnPath.empty?(empty_pop)

      spine =
        Path.new!()
        |> Path.move_to!(0.0, 100.0)
        |> Path.quad_to!(150.0, 0.0, 300.0, 100.0)

      {:ok, pop} = PathOnPath.new(spine, tolerance: 0.25)
      refute PathOnPath.empty?(pop)

      assert {:ok, retained} = PathOnPath.spine(pop)
      assert Path.vertex_count!(retained) > 0

      src =
        Path.new!()
        |> Path.add_rect!(0.0, -10.0, 80.0, 20.0)

      dst =
        Path.new!()
        |> PathOnPath.apply!(pop, src, origin: {10.0, 0.0}, flags: [:flat_corners])

      assert Path.vertex_count!(dst) > 0

      assert {:ok, reset_pop} = PathOnPath.reset(pop)
      assert PathOnPath.empty?(reset_pop)
    end
  end
end
