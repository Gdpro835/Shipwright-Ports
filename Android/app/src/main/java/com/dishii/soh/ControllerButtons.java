package com.dishii.soh;

public class ControllerButtons {
    // Xbox Buttons
    public static final int BUTTON_A = 0;
    public static final int BUTTON_B = 1;
    public static final int BUTTON_X = 2;
    public static final int BUTTON_Y = 3;
    public static final int BUTTON_LB = 9; // Left Bumper
    public static final int BUTTON_RB = 10; // Right Bumper
    public static final int BUTTON_BACK = 4;
    public static final int BUTTON_START = 6;
    public static final int BUTTON_DPAD_UP = 11;
    public static final int BUTTON_DPAD_DOWN = 12;
    public static final int BUTTON_DPAD_LEFT = 13;
    public static final int BUTTON_DPAD_RIGHT = 14;
    // Extra raw channels on the 18-button "Touch Overlay" virtual controller. They are
    // deliberately outside the game controller mapping (which only uses b0..b4, b6,
    // b7..b8 as stick clicks, b9..b14), so the game engine never sees them; native
    // enhancements read them directly from the SDL joystick.
    public static final int BUTTON_ZR_ITEM = 5; // guide: Use Item (ZR) channel
    public static final int BUTTON_NONE = 7; // left stick click: deliberately inert

    // Xbox Axis (Joysticks and Triggers)
    public static final int AXIS_LX = 0;  // Left stick X
    public static final int AXIS_LY = 1;  // Left stick Y
    public static final int AXIS_RX = 2;  // Right stick X
    public static final int AXIS_RY = 3;  // Right stick Y
    // Negative values tell MainActivity's generic touch handler to write an SDL axis.
    public static final int AXIS_LT = -4; // Left Trigger (SDL axis 4)
    public static final int AXIS_RT = -5; // Right Trigger (SDL axis 5)
}
