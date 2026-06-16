# MCPLaylist

Turn youtube playlists into minecraft music resource packs.

# Requirements

- needs yt-dlp and zip installed
- Currently only supports java edition
- Currently only works on linux

# Usage

## Compilation

```sh
gcc main.c -o mcplaylist
```

## Run

```
./mcplaylist [pack_name] [youtube_url]
```

The output resource pack file will be generated at output/[pack_name].zip

Now add this pack to Minecraft and use `/playsound` to play the songs
