#include <ctype.h>
#include <dirent.h>
#include <math.h>
#include <md5.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <unistd.h>

#define VERSION "0.1"

#define DEFAULT_DESCRIPTION "Pack made with mcplaylist"

struct MusicPack {
  char *name;
  char *description;
};

// return number of files in cwd
int count_files_in_cwd() {
  DIR *dir = opendir(".");
  int cnt = 0;

  while (readdir(dir) != NULL) {
    cnt++;
  }

  closedir(dir);

  return cnt - 2;
}

// populates the given char pointer array with names of files in cwd
void get_filenames_in_cwd(char **files_list) {

  int i = 0;

  DIR *dir = opendir(".");

  struct dirent *entry;

  while ((entry = readdir(dir)) != NULL) {
    if ((strcmp(entry->d_name, ".") && strcmp(entry->d_name, ".."))) {
      files_list[i] = strdup(entry->d_name);
      i++;
    }
  }
  closedir(dir);
}

// estimate a roughly safe buffer size for sounds.json file
int estimate_sound_json_buffer_size(int songs_count) {
  return 4 + songs_count * 250;
}

// create namespac
void bootstrap_resource_pack_dir(char *pack_name) {
  chdir("output");
  mkdir(pack_name, 0755);
  chdir(pack_name);
}

// creates the pack.mcmeta file
void write_mcmeta(char *description) {
  FILE *mcmeta_fd = fopen("pack.mcmeta", "w");

  char *mcmeta_contents = "{\n"
                          "  \"pack\": {\n"
                          "    \"pack_format\": 15,\n"
                          "    \"supported_formats\": [\n"
                          "      15,\n"
                          "      255\n"
                          "    ],\n"
                          "    \"min_format\": 15,\n"
                          "    \"max_format\": 255,\n"
                          "    \"description\": \"%s\"\n"
                          "  }\n"
                          "}\n";

  fprintf(mcmeta_fd, mcmeta_contents, description);
  fclose(mcmeta_fd);
}

// executes yt-dlp to download all songs from given URL
void download_songs(char *URL) {

  mkdir("assets/", 0755);
  chdir("assets/");

  mkdir("minecraft/", 0755);
  chdir("minecraft/");

  mkdir("sounds", 0755);
  chdir("sounds/");

  mkdir("records", 0755);
  chdir("records/");

  char download_command[1024];

  snprintf(download_command, sizeof(download_command),
           "yt-dlp --extract-audio --audio-format vorbis %s", URL);

  system(download_command);

  chdir("../../../..");

  return;
}

// replaces given string inplace with a minecraft compatible text
void clean_song_label(char *label) {

  size_t len = strlen(label);

  label[len - 17] = '\0';

  int j = 0;

  for (int i = 0; label[i] != '\0'; i++) {
    if (isalnum(label[i])) {

      if ('A' <= label[i] && label[i] <= 'Z') {
        label[i] += 32;
      }

      label[j] = label[i];
      j++;
    }
  }

  label[j] = '\0';
}

// applies clean_song_labels() on a file names array while also renaming files
void clean_song_labels(char **filenames, int file_count, char *packname) {
  for (int i = 0; i < file_count; i++) {
    char *old_name = strdup(filenames[i]);
    clean_song_label(filenames[i]);

    char *label_with_prefix = malloc(strlen(packname) + strlen(filenames[i]) +
                                     (int)log(i + 1) + 1 + 2);

    sprintf(label_with_prefix, "%s.%d.%s", packname, i + 1, filenames[i]);
    filenames[i] = label_with_prefix;

    char filename_with_ext[strlen(filenames[i]) + 4];
    strcpy(filename_with_ext, filenames[i]);
    strcat(filename_with_ext, ".ogg");
    rename(old_name, filename_with_ext);
  }
}

// creates sounds.json file
void write_sonnds_json(char *packname) {

  chdir("assets/minecraft/sounds/records/");

  int songs_count = count_files_in_cwd();
  char *song_labels[songs_count];

  get_filenames_in_cwd(song_labels);
  clean_song_labels(song_labels, songs_count, packname);

  chdir("../..");

  FILE *sounds_json_fd = fopen("sounds.json", "w");

  int buffer_size = estimate_sound_json_buffer_size(songs_count);

  char sounds_json_contents[buffer_size];
  sounds_json_contents[0] = '\0';

  char song_json[250] = "";

  char flag_comma = true;

  for (int i = 0; i < songs_count; i++) {

    if (i == songs_count - 1) {
      flag_comma = false;
    }

    sprintf(song_json,
            "  \"music.%s\": {\n"
            "    \"sounds\": [\n"
            "      {\n"
            "        \"name\": \"records/%s\",\n"
            "        \"stream\": true\n"
            "      }\n"
            "    ]\n"
            "  }%s\n",
            song_labels[i], song_labels[i], flag_comma ? "," : "");

    strcat(sounds_json_contents, song_json);
  }

  fprintf(sounds_json_fd, "{\n%s}", sounds_json_contents);
  fclose(sounds_json_fd);

  chdir("../..");
}

// zips the resource pack folder
int zip_resource_pack(char *pack_name) {

  char command[200];
  sprintf(command, "zip ../%s.zip -r .", pack_name);
  system(command);

  return 0;
}

int main(int argc, char **argv) {

  char *URL = argv[2];

  struct MusicPack pack = {argv[1], DEFAULT_DESCRIPTION};

  if (pack.name == NULL) {
    printf("Missing pack_name as first argument");
    return 1;
  }
  if (URL == NULL) {
    printf("Missing URL as second argument");
    return 1;
  }

  bootstrap_resource_pack_dir(pack.name);

  write_mcmeta(pack.description);

  download_songs(URL);

  write_sonnds_json(pack.name);

  zip_resource_pack(pack.name);

  printf("Resource pack created at output/%s.zip", pack.name);
}
