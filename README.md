# engine-cli
A command-line tool for importing music inot an Engine DJ library.

It scans a music dir, copies audio files and creates or updates an Engine DJ databasea.

## intended workflow
**requiredments**
* nix
* rsync

With nix installed, run from your terminal:
```shell
nix run github:yourne/engine-cli -- import ./<music-dir> ./<library-dir>`
```
where the `<music-dir>` folder contains a set of songs. 
The destination folder will contain a copy of the music and a sql database 
ready to read by Engine OS.

To copy the newly created database to your sd card (or any other storage device):
```shell
rsync -av ./<library-dir>/ /mnt/<sdcard>/
```
Once your playlist/crates are prepared in the Denon hardware, to sync the 
beatgrid, cues, tempos, keys waveforms into the local database, (and override
any local changes):
```shell
rsync -av /mnt/<sdcard>/ <library-dir>`
```

If you want to add a new song to the database, you run again
`nix run github:yourne/engine-cli -- import <music-dir> <library-dir>`
and only the new songs will be insert into the database.

The song analysis -- waveforms, tempo, key -- is left to the Engine DJ OS 
because it isn't a trivial task: new songs are flagged as "not analyzed" for
this purposes.
