#include <iostream>
#include <fmt/core.h>
#include <mpi.h>
#include <memory>

#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"
#define STB_IMAGE_WRITE_IMPLEMENTATION
#include "stb_image_write.h"
#include "escala_grises.h"

uint8_t* image_data = nullptr;
uint8_t* gray_image_data = nullptr;

int main(int argc, char **argv)
{
    // Initialize MPI
    MPI_Init(&argc, &argv);
    int rank, nproc;

    MPI_Comm_rank(MPI_COMM_WORLD, &rank);
    MPI_Comm_size(MPI_COMM_WORLD, &nproc);

    int padding = 0;
    int inicio_fila;
    int fin_fila;
    int width = 0, height = 0, channels = 0;
    int delta = 0;
    if (rank == 0)
    {
        // Load image only on root process
        image_data = stbi_load("input_image.jpg", &width, &height, &channels, STBI_rgb);
        if (!image_data) {
            fmt::println("Error: Could not load image");
            MPI_Abort(MPI_COMM_WORLD, 1);
        }

        channels = 3;
        // Calculate delta BEFORE allocating memory
        delta = std::ceil(height * 1.0 / nproc);
        padding = delta * nproc - height;
        // Allocate extra space for padding
        gray_image_data = new uint8_t[delta * nproc * width];
        fmt::println("Image loaded: width={}, height={}, channels={}, delta={}, padding={}", width, height, channels, delta, padding);
    }

    MPI_Bcast(&width, 1, MPI_INT, 0, MPI_COMM_WORLD);
    MPI_Bcast(&height, 1, MPI_INT, 0, MPI_COMM_WORLD);
    MPI_Bcast(&channels, 1, MPI_INT, 0, MPI_COMM_WORLD);
    MPI_Bcast(&padding, 1, MPI_INT, 0, MPI_COMM_WORLD);
    MPI_Bcast(&delta, 1, MPI_INT, 0, MPI_COMM_WORLD);

    inicio_fila = rank * delta;
    fin_fila = (rank + 1) * delta;
    if (fin_fila > height + padding)
        fin_fila = height + padding;
    int filas_proceso = fin_fila - inicio_fila;
    std::unique_ptr<uint8_t[]> sub_image_data(new uint8_t[filas_proceso * width * channels]);

    if (rank == 0)
    {
        for (int i = 1; i < nproc; ++i)
        {
            int inicio = i * delta * width * channels;
            int filas = delta;
            if (inicio + filas * width * channels > (height + padding) * width * channels)
                filas = height + padding - i * delta;
            MPI_Send(image_data + inicio, filas * width * channels, MPI_UNSIGNED_CHAR, i, 0, MPI_COMM_WORLD);
        }
        std::memcpy(sub_image_data.get(), image_data, filas_proceso * width * channels);
    }
    else
    {
        MPI_Recv(sub_image_data.get(), filas_proceso * width * channels, MPI_UNSIGNED_CHAR, 0, 0, MPI_COMM_WORLD, MPI_STATUS_IGNORE);
    }
    std::unique_ptr<uint8_t[]> sub_gray_image_data(new uint8_t[filas_proceso * width]);
    rgb_to_grayscale(sub_image_data.get(), sub_gray_image_data.get(), width, filas_proceso);
    if (rank == 0)
    {
        std::memcpy(gray_image_data, sub_gray_image_data.get(), filas_proceso * width);
        for (int i = 1; i < nproc; ++i)
        {
            int inicio = i * delta * width;
            int filas = delta;
            if (inicio + filas * width > (height + padding) * width)
                filas = height + padding - i * delta;
            MPI_Recv(gray_image_data + inicio, filas * width, MPI_UNSIGNED_CHAR, i, 0, MPI_COMM_WORLD, MPI_STATUS_IGNORE);
        }
    }
    else
    {
        MPI_Send(sub_gray_image_data.get(), filas_proceso * width, MPI_UNSIGNED_CHAR, 0, 0, MPI_COMM_WORLD);
    }
    if (rank == 0)
    {
        // Save the grayscale image
        stbi_write_png("output_image.png", width, height, 1, gray_image_data, width);
        stbi_image_free(image_data);
        delete[] gray_image_data;
    }

    std::cout.flush();

    MPI_Finalize();

    return 0;
}