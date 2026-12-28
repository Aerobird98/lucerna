# Plays a game in words (lucerna GAME --text): the lines of a file are
# typed to it, in a store of its own (a copy of the store `FROM`, or empty),
# and it must end as a game left does, having said `SAYS` on the way.
#   cmake -DLUCERNA=... -DGAME=... -DLINES=... -DFROM=... -DSTORE=... -DSAYS=... -P text.cmake
file(REMOVE_RECURSE ${STORE})
file(MAKE_DIRECTORY ${STORE})
if(FROM)
    file(COPY ${FROM}/ DESTINATION ${STORE})
endif()
execute_process(COMMAND ${LUCERNA} ${GAME} --text --store ${STORE} INPUT_FILE ${LINES}
                OUTPUT_VARIABLE said ERROR_VARIABLE failed RESULT_VARIABLE code)
if(NOT code EQUAL 0)
    message(FATAL_ERROR "the text view ended with ${code}: ${failed}\n${said}")
endif()
string(FIND "${said}" "${SAYS}" at)
if(at EQUAL -1)
    message(FATAL_ERROR "the text view did not say \"${SAYS}\":\n${said}")
endif()
