defmodule Blendend.Style.ColorTest do
  use ExUnit.Case, async: true

  alias Blendend.Style.Color

  describe "alpha!/1 and set_alpha/2" do
    test "updates alpha while preserving RGB channels and leaving original immutable" do
      original = Color.rgb!(10, 20, 30, 0)
      assert Color.alpha!(original) == 0

      assert {:ok, updated} = Color.set_alpha(original, 180)
      assert Color.alpha!(updated) == 180
      assert Color.components!(updated) == {10, 20, 30, 180}

      # Original color resource remains unchanged
      assert Color.components!(original) == {10, 20, 30, 0}
    end

    test "alpha/2 raises Blendend.Error on invalid color resource" do
      assert_raise Blendend.Error, fn ->
        Color.alpha(:not_a_color, 180)
      end
    end
  end
end
