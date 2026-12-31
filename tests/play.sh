#!/bin/sh
# Plays the scripts in tests/play with real keys. usage: play.sh path/to/ratos
# Needs a display; in CI it runs under xvfb.
here=$(cd "$(dirname "$0")" && pwd)
ratos=$1
data=$(mktemp -d)
language=pt
# On Windows, python3 may be only the shortcut to the Microsoft Store.
python=python3
"$python" -c "" 2>/dev/null || python=python
trap 'rm -rf "$data"' EXIT

# play SCRIPT SAVE_FOLDER [options]
play() {
    script=$1
    folder=$data/$2
    shift 2
    mkdir -p "$folder"
    if "$ratos" --no-audio --reduce-motion --lang $language --data "$folder" --script "$here/play/$script" "$@"; then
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
# Corrupt the header, then try an intact envelope with an unreadable match.
for kind in header payload; do
    trial="recovery-$kind"
    cp -R "$data/run" "$data/$trial" || exit 1
    file="$data/$trial/saves/1/run.dat"
    cp "$file" "$file.bak" || exit 1
    if [ "$kind" = header ]; then
        sed -i.old '1s/^#/!/' "$file" # the Mac's sed wants a suffix
    else
        "$python" - "$file" <<'PY' || exit 1
import sys
from pathlib import Path
f = Path(sys.argv[1])
body = f.read_bytes().split(b"match ", 1)[0] + b"match 999\n"
h = 2166136261
for byte in body:
    h = ((h ^ byte) * 16777619) & 0xffffffff
f.write_bytes(body + f"end {h:08x}\n".encode())
PY
    fi
    play 19-run-guardada.txt "$trial" --scene desk
done
play 19-run-guardada.txt run --scene desk # goes on from the run the last one left
play 20-perdas.txt run --scene desk # the same run, and what it lost
play 21-monitor.txt run --scene desk # and the whole monitor over it
play 22-autonoma.txt autonoma --scene desk
play 23-aliado.txt aliado --scene desk
play 24-aliado-de-volta.txt aliado --scene desk # the same run, from the save
play 25-bancada.txt bancada --scene desk
play 45-bancada-run.txt bancada-run --scene desk
play 26-achados.txt achados --scene desk
play 27-paradas.txt paradas --scene studio --mission acordar
play 28-diagnosticos.txt diagnosticos --scene arena --field passo
play 29-memoria.txt memoria --scene studio --mission acordar
play 30-folego.txt folego --scene arena --field folego
play 8-explica.txt compact --scene studio --mission ronda --grid 80x30
play 3-editor.txt wide --scene desk --grid 144x48
play 29-memoria.txt tall --scene studio --mission acordar --grid 100x42
play 31-estruturas-monitor.txt structures --scene arena --field passo
play 32-observacao.txt observacao --scene arena --field passo
play 33-mouse.txt mouse --scene studio --mission acordar --grid 80x30
play 34-mouse-arena.txt mouse-arena --scene arena --field passo
play 35-dicas.txt dicas --scene arena --field rodadas
play 36-academia.txt academia --scene desk
play 37-historia.txt historia --scene desk
play 38-catalogo.txt catalogo --scene desk
play 40-divisorias.txt divisorias --scene desk
play 41-mensagens.txt mensagens --scene desk
play 42-memorias.txt memorias --scene desk
play 43-alocadores.txt alocadores --scene desk
play 46-laboratorio.txt laboratorio --scene desk
play 41-autonomo.txt autonomo --scene arena --field migalhas
play 43-treino-api.txt treino-api --scene desk
play 44-treino-api-volta.txt treino-api --scene api
play 49-funcoes.txt funcoes --scene studio --mission saida
play 50-desenhos.txt desenhos --scene studio --mission piramide
play 51-threads.txt threads --scene studio --mission cofre
play 52-bits.txt bits --scene studio --mission terminal
play 53-callbacks.txt callbacks --scene studio --mission despacho
play 54-papeis.txt papeis --scene arena --field papeis
play 55-manual-guiado.txt manual-guiado --scene desk
play 56-manual-volta.txt manual-guiado --scene desk # the same save, opened again
play 57-kernel.txt kernel --scene studio --mission celula
test -s "$data/kernel/ratkernel-1/kernel.c" && test -s "$data/kernel/ratkernel-1/carrega.c" || exit 1
play 58-rota.txt rota --scene desk
play 59-rota-veterano.txt rota-veterano --scene desk
play 60-textos.txt textos --scene studio --mission seta
play 61-bilhetes.txt bilhetes --scene arena --field bilhete
play 62-semiautomatico.txt semiautomatico --scene arena --field migalhas
play 63-r07.txt r07 --scene arena --field entrega
play 63-r07.txt r07-compacto --scene arena --field entrega --grid 80x30
play 64-r07-modulos.txt r07-modulos --scene desk
play 66-r07-porque.txt r07-porque --scene studio --mission ronda
play 66-r07-porque.txt r07-porque-80 --scene studio --mission ronda --grid 80x30
play 66-r07-porque.txt r07-porque-144 --scene studio --mission ronda --grid 144x48
play 67-agora.txt agora --scene studio --mission acordar
play 67-agora.txt agora-144 --scene studio --mission acordar --grid 144x48
play 69-capitulo-3.txt capitulo-3 --scene desk
language=en
play 65-ingles-r07.txt ingles-r07 --scene arena --field entrega
play 68-ingles-agora.txt ingles-agora --scene desk
play 39-ingles.txt ingles --scene desk
play 45-ingles-memorias.txt ingles-memorias --scene desk
play 46-ingles-arena.txt ingles-arena --scene arena --field curva
play 47-ingles-run.txt ingles-run --scene desk
play 48-ingles-treino-api.txt ingles-treino-api --scene desk
