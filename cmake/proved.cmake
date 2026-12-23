# A game in words that fails leaves a proof, and the proof plays again to
# the same end (lucerna GAME --text, then --text --proof): the lines of a
# file are typed to the game in a store of its own; it must fail saying
# `SAYS`, keep one proof there, and the proof must say all it said again.
#   cmake -DLUCERNA=... -DGAME=... -DLINES=... -DSTORE=... -DSAYS=... -P proved.cmake
file(REMOVE_RECURSE ${STORE})
file(MAKE_DIRECTORY ${STORE})
execute_process(COMMAND ${LUCERNA} ${GAME} --text --store ${STORE} INPUT_FILE ${LINES}
                OUTPUT_VARIABLE said ERROR_VARIABLE failed RESULT_VARIABLE code)
if(code EQUAL 0)
    message(FATAL_ERROR "the game did not fail:\n${said}")
endif()
string(FIND "${said}${failed}" "${SAYS}" at)
if(at EQUAL -1)
    message(FATAL_ERROR "the game did not fail with \"${SAYS}\":\n${said}${failed}")
endif()
file(GLOB proofs ${STORE}/.proofs/*.proof)
list(LENGTH proofs count)
if(NOT count EQUAL 1)
    message(FATAL_ERROR "the game left ${count} proofs, not one:\n${failed}")
endif()
if(EXISTS ${STORE}/.box)
    message(FATAL_ERROR "the black box of a run that ended is still there")
endif()
execute_process(COMMAND ${LUCERNA} ${GAME} --text --proof ${proofs}
                OUTPUT_VARIABLE again ERROR_VARIABLE failedAgain RESULT_VARIABLE codeAgain)
if(codeAgain EQUAL 0)
    message(FATAL_ERROR "the proof did not fail:\n${again}")
endif()
if(NOT "${again}" STREQUAL "${said}")
    message(FATAL_ERROR "the proof said otherwise.\nThe game:\n${said}\nIts proof:\n${again}")
endif()
