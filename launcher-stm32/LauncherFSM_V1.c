#include <stdio.h>
#include <stdbool.h>

/*
    Launcher state machine:

    SAFE -> ARMING -> ARMED -> LAUNCHING -> COMPLETE
      ^       |         |          |
      |       v         v          v
      +----- ERROR <----+----------+
*/

typedef enum {
    STATE_SAFE,
    STATE_ARMING,
    STATE_ARMED,
    STATE_LAUNCHING,
    STATE_COMPLETE,
    STATE_ERROR
} LauncherState;

typedef struct {
    bool arm_switch;
    bool launch_command;
    bool aircraft_present;
    bool system_ready;
    bool emergency_stop;
    bool launch_complete;
    bool timeout;
} LauncherInputs;

typedef struct {
    bool safe_indicator;
    bool arm_indicator;
    bool launch_output;
    bool error_indicator;
} LauncherOutputs;


// Convert a state into readable text
const char *getStateName(LauncherState state) {
    switch (state) {
        case STATE_SAFE:
            return "SAFE";

        case STATE_ARMING:
            return "ARMING";

        case STATE_ARMED:
            return "ARMED";

        case STATE_LAUNCHING:
            return "LAUNCHING";

        case STATE_COMPLETE:
            return "COMPLETE";

        case STATE_ERROR:
            return "ERROR";

        default:
            return "UNKNOWN";
    }
}


// Turn all outputs off
void setSafeOutputs(LauncherOutputs *output) {
    output->safe_indicator = false;
    output->arm_indicator = false;
    output->launch_output = false;
    output->error_indicator = false;
}


// Set outputs based only on the current state
void updateOutputs(LauncherState state, LauncherOutputs *output) {
    setSafeOutputs(output);

    switch (state) {
        case STATE_SAFE:
            output->safe_indicator = true;
            break;

        case STATE_ARMED:
            output->arm_indicator = true;
            break;

        case STATE_LAUNCHING:
            output->launch_output = true;
            break;

        case STATE_ERROR:
            output->error_indicator = true;
            break;

        default:
            break;
    }
}


// Update the launcher state machine
void updateLauncher(LauncherState *state,
                    const LauncherInputs *input,
                    LauncherOutputs *output) {
    
    /*
        Detect a new launch-command press.
        This prevents a held button from causing repeated launches.
    */
    static bool previous_launch_command = false;

    bool launch_pressed =
        input->launch_command && !previous_launch_command;

    previous_launch_command = input->launch_command;


    // Emergency stop has priority over every other condition.
    if (input->emergency_stop && *state != STATE_ERROR) {
        *state = STATE_ERROR;
    }


    switch (*state) {

        case STATE_SAFE:
        // No launcher output is allowed in SAFE.
            if (input->arm_switch) {
                *state = STATE_ARMING;
            }
            break;


        case STATE_ARMING:
        // All required safety conditions must be true.
            if (!input->arm_switch) {
                *state = STATE_SAFE;
            }
            else if (!input->aircraft_present) {
                *state = STATE_ERROR;
            }
            else if (!input->system_ready) {
                *state = STATE_ERROR;
            }
            else if (input->emergency_stop) {
                *state = STATE_ERROR;
            }
            else {
                *state = STATE_ARMED;
            }
            break;


        case STATE_ARMED:
        // The system is armed, but the launcher is inactive.
            if (!input->arm_switch) {
                *state = STATE_SAFE;
            }
            else if (!input->aircraft_present) {
                *state = STATE_ERROR;
            }
            else if (!input->system_ready) {
                *state = STATE_ERROR;
            }
            else if (input->emergency_stop) {
                *state = STATE_ERROR;
            }
            else if (launch_pressed) {
                *state = STATE_LAUNCHING;
            }
            break;


        case STATE_LAUNCHING:
        // Stop immediately if an emergency stop or timeout occurs.
            if (input->emergency_stop) {
                *state = STATE_ERROR;
            }
            else if (input->timeout) {
                *state = STATE_ERROR;
            }
            else if (input->launch_complete) {
                *state = STATE_COMPLETE;
            }
            break;


        case STATE_COMPLETE:
        // The launch output remains off after completion.
            if (!input->arm_switch) {
                *state = STATE_SAFE;
            }
            break;


        case STATE_ERROR:
            /*
                The system can leave ERROR only after:
                1. The arm switch is released.
                2. The emergency stop is released.
            */
            if (!input->arm_switch &&
                !input->emergency_stop) {
                
                *state = STATE_SAFE;
            }
            break;


        default:
        // Unknown states always go to ERROR.
            *state = STATE_ERROR;
            break;
    }


// Outputs are generated from the resulting state. (Moore)
    updateOutputs(*state, output);
}


// Display the current system status
void printStatus(LauncherState state,
                 const LauncherOutputs *output) {
    
    printf(
        "State: %-10s | Safe LED: %s | Arm LED: %s | Launch Output: %s | Error LED: %s\n",
        getStateName(state),
        output->safe_indicator ? "ON " : "OFF",
        output->arm_indicator ? "ON " : "OFF",
        output->launch_output ? "ON " : "OFF",
        output->error_indicator ? "ON " : "OFF"
    );
}


int main(void) {
    LauncherState state = STATE_SAFE;

    LauncherInputs input = {
        .arm_switch = false,
        .launch_command = false,
        .aircraft_present = false,
        .system_ready = false,
        .emergency_stop = false,
        .launch_complete = false,
        .timeout = false
    };

    LauncherOutputs output;

    printf("Launcher state machine starting...\n\n");


    // Initial state
    updateLauncher(&state, &input, &output);
    printStatus(state, &output);


    // Aircraft is installed and system is ready
    input.aircraft_present = true;
    input.system_ready = true;


    // Arm switch is activated
    input.arm_switch = true;
    updateLauncher(&state, &input, &output);
    printStatus(state, &output);


    // Move from ARMING to ARMED
    updateLauncher(&state, &input, &output);
    printStatus(state, &output);


    // New launch command is received
    input.launch_command = true;
    updateLauncher(&state, &input, &output);
    printStatus(state, &output);


    // Release the launch command
    input.launch_command = false;
    updateLauncher(&state, &input, &output);
    printStatus(state, &output);


    // Launch is complete
    input.launch_complete = true;
    updateLauncher(&state, &input, &output);
    printStatus(state, &output);


    // Release the arm switch and return to SAFE
    input.arm_switch = false;
    input.launch_complete = false;

    updateLauncher(&state, &input, &output);
    printStatus(state, &output);


    return 0;
}
