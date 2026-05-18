#define _XOPEN_SOURCE 700

#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/stat.h>
#include <string.h>
#include <errno.h>

#define BUFFER_SIZE 65536

typedef struct {
    int thread_id;
    int source_fd;
    int target_fd;
    off_t start;
    off_t end;
} ThreadData;

pthread_mutex_t progress_mutex = PTHREAD_MUTEX_INITIALIZER;

off_t total_copied = 0;
off_t total_size = 0;
int next_progress = 10;
int error_flag = 0;

void *worker_thread(void *arg) {
    ThreadData *data = (ThreadData *)arg;

    char *buffer = malloc(BUFFER_SIZE);
    if (buffer == NULL) {
        perror("Buffer ayrilamadi");
        error_flag = 1;
        return NULL;
    }

    off_t current = data->start;
    off_t remaining = data->end - data->start;

    pthread_mutex_lock(&progress_mutex);
    printf("Thread %d: %lld - %lld byte araligini isliyor.\n",
           data->thread_id,
           (long long)data->start,
           (long long)(data->end - 1));
    pthread_mutex_unlock(&progress_mutex);

    while (remaining > 0) {
        size_t to_read = remaining < BUFFER_SIZE ? remaining : BUFFER_SIZE;

        ssize_t read_bytes = pread(data->source_fd, buffer, to_read, current);
        if (read_bytes <= 0) {
            perror("Okuma hatasi");
            error_flag = 1;
            break;
        }

        ssize_t written_total = 0;
        while (written_total < read_bytes) {
            ssize_t written = pwrite(
                data->target_fd,
                buffer + written_total,
                read_bytes - written_total,
                current + written_total
            );

            if (written <= 0) {
                perror("Yazma hatasi");
                error_flag = 1;
                free(buffer);
                return NULL;
            }

            written_total += written;
        }

        current += read_bytes;
        remaining -= read_bytes;

        pthread_mutex_lock(&progress_mutex);
        total_copied += read_bytes;

        int percent = (int)((total_copied * 100) / total_size);
        if (percent >= next_progress) {
            printf("Ilerleme: %d%%  (%lld / %lld byte)\n",
                   percent,
                   (long long)total_copied,
                   (long long)total_size);
            next_progress += 10;
        }

        pthread_mutex_unlock(&progress_mutex);
    }

    free(buffer);
    return NULL;
}

int main(int argc, char *argv[]) {
    if (argc != 4) {
        printf("Kullanim: %s kaynak_dosya hedef_dosya thread_sayisi\n", argv[0]);
        return 1;
    }

    char *source_file = argv[1];
    char *target_file = argv[2];
    int thread_count = atoi(argv[3]);

    if (thread_count <= 0 || thread_count > 128) {
        printf("Hata: Thread sayisi 1 ile 128 arasinda olmalidir.\n");
        return 1;
    }

    int source_fd = open(source_file, O_RDONLY);
    if (source_fd < 0) {
        perror("Kaynak dosya acilamadi");
        return 1;
    }

    struct stat file_stat;
    if (fstat(source_fd, &file_stat) < 0) {
        perror("Dosya boyutu alinamadi");
        close(source_fd);
        return 1;
    }

    total_size = file_stat.st_size;

    int target_fd = open(target_file, O_CREAT | O_WRONLY | O_TRUNC, 0644);
    if (target_fd < 0) {
        perror("Hedef dosya acilamadi");
        close(source_fd);
        return 1;
    }

    if (ftruncate(target_fd, total_size) < 0) {
        perror("Hedef dosya boyutu ayarlanamadi");
        close(source_fd);
        close(target_fd);
        return 1;
    }

    pthread_t *threads = malloc(sizeof(pthread_t) * thread_count);
    ThreadData *thread_data = malloc(sizeof(ThreadData) * thread_count);

    if (threads == NULL || thread_data == NULL) {
        printf("Bellek ayrilamadi.\n");
        close(source_fd);
        close(target_fd);
        return 1;
    }

    off_t part_size = total_size / thread_count;
    off_t start = 0;

    printf("Kaynak dosya: %s\n", source_file);
    printf("Hedef dosya : %s\n", target_file);
    printf("Dosya boyutu: %lld byte\n", (long long)total_size);
    printf("Thread sayisi: %d\n\n", thread_count);

    for (int i = 0; i < thread_count; i++) {
        thread_data[i].thread_id = i + 1;
        thread_data[i].source_fd = source_fd;
        thread_data[i].target_fd = target_fd;
        thread_data[i].start = start;

        if (i == thread_count - 1) {
            thread_data[i].end = total_size;
        } else {
            thread_data[i].end = start + part_size;
        }

        start = thread_data[i].end;

        if (pthread_create(&threads[i], NULL, worker_thread, &thread_data[i]) != 0) {
            printf("Thread olusturulamadi.\n");
            error_flag = 1;
            break;
        }
    }

    for (int i = 0; i < thread_count; i++) {
        pthread_join(threads[i], NULL);
    }

    close(source_fd);
    close(target_fd);

    free(threads);
    free(thread_data);

    if (error_flag) {
        printf("\nIslem hata ile tamamlandi.\n");
        return 1;
    }

    printf("\nKopyalama tamamlandi.\n");
    printf("Veri butunlugu icin su komutu kullanabilirsiniz:\n");
    printf("cmp %s %s\n", source_file, target_file);

    return 0;
}