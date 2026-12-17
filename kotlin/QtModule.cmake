# The Kotlin compiler emits hoisted module-scope var declarations after
# their references. Qt warns once per reference. Move only uninitialised
# top-level declarations, leaving every initialiser in its original place.
file(READ "${MODULE}" js)
string(REGEX MATCHALL "\nvar [A-Za-z_$][A-Za-z0-9_$]*;" declarations "${js}")
string(REPLACE ";;" ";" declarations "${declarations}")
string(REGEX REPLACE "\nvar [A-Za-z_$][A-Za-z0-9_$]*;" "\n" js "${js}")
file(WRITE "${MODULE}" "${declarations}\n${js}")
