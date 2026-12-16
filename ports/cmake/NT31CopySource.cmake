# Copies the source tree SOURCE to DESTINATION. Symbolic links stay links,
# also those whose target is not in the tree (cmake -E copy_directory fails
# for them, e.g. zxing-cpp in MuPDF).
file(COPY ${SOURCE}/ DESTINATION ${DESTINATION})
