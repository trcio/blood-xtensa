# near_blood.c stands for the Blood object, which blood_replace() puts here, ahead of the files. The linker takes this
# component before `main`, so the code of `main` comes after the gap. The first case checks that.
idf_component_register(SRCS "near_blood.c" "near.c" "gap.c" WHOLE_ARCHIVE)
