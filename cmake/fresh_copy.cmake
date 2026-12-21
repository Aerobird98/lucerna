# cmake -DFROM=DIR -DTO=DIR -P cmake/fresh_copy.cmake: TO becomes a copy of
# FROM and nothing else (a store for a test to start from).
file(REMOVE_RECURSE ${TO})
file(COPY ${FROM}/ DESTINATION ${TO})
