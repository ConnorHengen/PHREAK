# Usage from project root
# cmake -DSLOT=opening -DINPUT=/path/to/master.mp4 -P tools/import-film.cmake
if(NOT SLOT MATCHES "^(opening|ending)$" OR NOT EXISTS "${INPUT}")
  message(FATAL_ERROR "Pass SLOT=opening or ending and INPUT pointing to your movie")
endif()
find_program(ENCODER ffmpeg REQUIRED)
set(dest "${CMAKE_CURRENT_LIST_DIR}/../assets/movies/${SLOT}")
execute_process(COMMAND "${ENCODER}" -v error -y -i "${INPUT}"
  -map 0:v:0 -vf "scale=800:450:force_original_aspect_ratio=decrease,pad=800:450:(ow-iw)/2:(oh-ih)/2,setsar=1,fps=24"
  -c:v libx264 -profile:v baseline -pix_fmt yuv420p -an -movflags +faststart
  "${dest}.tmp.mp4" COMMAND_ERROR_IS_FATAL ANY)
if(AUDIO)
  execute_process(COMMAND "${ENCODER}" -v error -y -i "${INPUT}" -map 0:a:0
    -ac 2 -ar 44100 -c:a pcm_s16le "${dest}.tmp.wav" COMMAND_ERROR_IS_FATAL ANY)
  file(RENAME "${dest}.tmp.wav" "${dest}.wav")
elseif(EXISTS "${dest}.wav")
  message(WARNING "Existing companion WAV remains active. Move it aside for silent playback.")
endif()
file(RENAME "${dest}.tmp.mp4" "${dest}.mp4")
