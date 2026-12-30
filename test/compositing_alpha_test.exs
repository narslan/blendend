defmodule Blendend.CompositingAndAlphaTest do
  use ExUnit.Case, async: true
  use Blendend.Draw

  alias Blendend.{Canvas, Image}
  alias Blendend.Canvas.Fill

  test "Image.from_canvas/1 creates an independent snapshot" do
    c = Canvas.new!(20, 20)
    Canvas.clear!(c, fill: rgb(255, 0, 0))

    assert {:ok, snap} = Image.from_canvas(c)
    assert {20, 20} = Image.size!(snap)
    assert {255, 0, 0, 255} = Image.pixel_at!(snap, 5, 5)

    # Mutating the canvas afterward must not change the snapshot
    Canvas.clear!(c, fill: rgb(0, 0, 255))
    assert {255, 0, 0, 255} = Image.pixel_at!(snap, 5, 5)
  end

  test "with_comp_op/2 scopes compositing operator and restores state" do
    c = Canvas.new!(40, 40)
    Canvas.clear!(c)
    Fill.rect!(c, 0, 0, 30, 30, fill: rgb(255, 220, 0))

    src_c = Canvas.new!(40, 40)
    Canvas.clear!(src_c)
    Fill.rect!(src_c, 10, 10, 30, 30, fill: rgb(0, 200, 255))
    src_img = Image.from_canvas!(src_c)

    # Run inside Draw context
    {:ok, _b64} =
      draw 40, 40 do
        clear(fill: rgb(255, 220, 0))

        with_comp_op :src_in do
          blit_image(src_img, 0, 0)
        end

        # Verify state was restored to :src_over by drawing a solid red pixel
        rect(0, 0, 5, 5, fill: rgb(255, 0, 0))

        snap = Image.from_canvas!(get_canvas())
        # Top-left was restored to :src_over -> red
        assert {255, 0, 0, 255} = Image.pixel_at!(snap, 2, 2)
        # Non-overlapping yellow area was erased by :src_in -> transparent
        assert {0, 0, 0, 0} = Image.pixel_at!(snap, 8, 8)
        # Overlapping region became cyan
        assert {0, 200, 255, 255} = Image.pixel_at!(snap, 20, 20)
      end
  end

  test "with_alpha/2 nests multiplicatively and restores global_alpha" do
    {:ok, _b64} =
      draw 20, 20 do
        c = get_canvas()
        assert_in_delta Canvas.global_alpha!(c), 1.0, 1.0e-6

        with_alpha 0.5 do
          assert_in_delta Canvas.global_alpha!(c), 0.5, 1.0e-6

          with_alpha 0.5 do
            assert_in_delta Canvas.global_alpha!(c), 0.25, 1.0e-6
          end

          assert_in_delta Canvas.global_alpha!(c), 0.5, 1.0e-6
        end

        assert_in_delta Canvas.global_alpha!(c), 1.0, 1.0e-6
      end
  end

  test "blit_image/4 applies :comp_op and :alpha options and restores state" do
    src_c = Canvas.new!(10, 10)
    Canvas.clear!(src_c, fill: rgb(255, 255, 255))
    src_img = Image.from_canvas!(src_c)

    {:ok, _b64} =
      draw 20, 20 do
        clear(fill: rgb(0, 0, 0))
        blit_image(src_img, 0, 0, alpha: 0.5)

        snap = Image.from_canvas!(get_canvas())
        {r, g, b, a} = Image.pixel_at!(snap, 5, 5)
        assert a == 255
        assert_in_delta r, 128, 2
        assert_in_delta g, 128, 2
        assert_in_delta b, 128, 2

        # Ensure subsequent draw uses full alpha (1.0)
        rect(12, 12, 5, 5, fill: rgb(255, 255, 255))
        snap2 = Image.from_canvas!(get_canvas())
        assert {255, 255, 255, 255} = Image.pixel_at!(snap2, 14, 14)
      end
  end
end
