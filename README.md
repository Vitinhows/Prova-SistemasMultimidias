Compilação e execução

Compilar 

gcc tx.c -o tx $(pkg-config --cflags --libs gstreamer-1.0)

gcc rx.c -o rx $(pkg-config --cflags --libs gstreamer-1.0)

Executar

Inicie o receptor (porta 5000, arquivo saida.mp4):

./rx 5000 saida.mp4
Inicie o transmissor (destino 127.0.0.1, porta 5000, bitrate 2000 kbps, largura 1280 px):

./tx 127.0.0.1 5000 2000 1280
