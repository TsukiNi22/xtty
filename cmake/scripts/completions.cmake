#**************************************************************#
#Edition:
#**  23/12/2026 by Tsukini
#
#File Name:
#**  completions.cmake
#
#File Description:
#**  Writes the shell completions of xtty (-DPROGRAM=<xtty> -DOUTPUT=<folder>)
#**************************************************************#
file(MAKE_DIRECTORY "${OUTPUT}")
foreach(entry "bash:xtty.bash" "zsh:_xtty" "fish:xtty.fish")
    string(REPLACE ":" ";" parts "${entry}")
    list(GET parts 0 shell)
    list(GET parts 1 name)
    execute_process(
        COMMAND "${PROGRAM}" --completion ${shell}
        OUTPUT_FILE "${OUTPUT}/${name}"
        COMMAND_ERROR_IS_FATAL ANY
    )
endforeach()
