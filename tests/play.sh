#!/bin/sh
# Plays the scripts in tests/play with real keys. usage: play.sh path/to/ratos
# Needs a display; in CI it runs under xvfb.
here=$(cd "$(dirname "$0")" && pwd)
ratos=$1
data=$(mktemp -d)
trap 'rm -rf "$data"' EXIT

# play SCRIPT SAVE_FOLDER [options]
play() {
    script=$1
    folder=$data/$2
    shift 2
    mkdir -p "$folder"
    if "$ratos" --no-audio --reduce-motion --lang pt --data "$folder" --script "$here/play/$script" "$@"; then
        echo "ok   $script"
    else
        echo "FAIL $script"
        exit 1
    fi
}

play 1-primeiro-dia.txt story
play 2-saves.txt story # goes on from the save the first one left
play 3-editor.txt editor --scene desk
play 4-arena.txt arena --scene arena --field curva
play 5-terminal.txt terminal --scene desk
play 6-retorno.txt retorno --scene studio --mission racao
play 7-execucao.txt execucao --scene arena --field passo
play 8-explica.txt explica --scene studio --mission ronda
play 9-foco.txt foco --scene studio --mission salas
play 10-batalha.txt batalha --scene desk
play 11-ferramentas.txt ferramentas --scene desk
play 12-conquista.txt conquista --scene desk
play 13-rodadas.txt rodadas --scene desk
play 14-estruturas.txt estruturas --scene studio --mission triagem
play 15-replay.txt replay --scene desk
record="$data/replay/saves/1/replay.txt"
grep -q '^RatOS-replay 1$' "$record" && grep -q '^result ' "$record" || exit 1
play 16-algoritmos.txt algoritmos --scene studio --mission encaixe
play 17-materiais.txt materiais --scene desk
play 18-run.txt run --scene desk
# Leave an intact generation but no primary, both after rotation and on first write.
for suffix in bak tmp; do
    trial="recovery-$suffix"
    cp -R "$data/run" "$data/$trial" || exit 1
    file="$data/$trial/saves/1/run.dat"
    if [ "$suffix" = tmp ]; then
        mv "$file.bak" "$data/old-run" 2>/dev/null || :
    fi
    mv "$file" "$file.$suffix" || exit 1
    play 19-run-guardada.txt "$trial" --scene desk
done
play 19-run-guardada.txt run --scene desk # goes on from the run the last one left
play 20-perdas.txt run --scene desk # the same run, and what it lost
play 21-monitor.txt run --scene desk # and the whole monitor over it
play 22-autonoma.txt autonoma --scene desk
play 23-aliado.txt aliado --scene desk
play 24-aliado-de-volta.txt aliado --scene desk # the same run, from the save
play 25-bancada.txt bancada --scene desk
play 26-achados.txt achados --scene desk
play 27-paradas.txt paradas --scene studio --mission acordar
play 28-diagnosticos.txt diagnosticos --scene arena --field passo
play 29-memoria.txt memoria --scene studio --mission acordar
play 30-folego.txt folego --scene arena --field folego
