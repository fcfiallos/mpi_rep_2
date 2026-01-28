#include <iostream>
#include <fmt/core.h>
#include <mpi.h>
#include <memory>
#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"
#define STB_IMAGE_WRITE_IMPLEMENTATION
#include "stb_image_write.h"
#include "escala_grises.h"

int main(int argc, char **argv)
{
    // Initialize MPI
    MPI_Init(&argc, &argv);
    int rank, nproc;

    MPI_Comm_rank(MPI_COMM_WORLD, &rank);
    MPI_Comm_size(MPI_COMM_WORLD, &nproc);

    int delta, padding, width, height, channels;
    uint8_t* image_data = nullptr;
    uint8_t* gray_image_data = nullptr;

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

    int inicio_fila = rank * delta;
    int fin_fila = (rank + 1) * delta;
    if (fin_fila > height + padding)
        fin_fila = height + padding;
    int filas_proceso = fin_fila - inicio_fila;
    std::unique_ptr<uint8_t[]> sub_image_data(new uint8_t[filas_proceso * width * channels]);
    if (rank == 0)
    {
        MPI_Scatter(image_data, delta * width * channels, MPI_UINT8_T,
                    sub_image_data.get(), delta * width * channels, MPI_UINT8_T,
                    0, MPI_COMM_WORLD);
    }
    else
    {
        MPI_Scatter(nullptr, delta * width * channels, MPI_UINT8_T,
                    sub_image_data.get(), delta * width * channels, MPI_UINT8_T,
                    0, MPI_COMM_WORLD);
    }
    // Each process converts its sub-image to grayscale
    std::unique_ptr<uint8_t[]> sub_gray_image_data(new uint8_t[filas_proceso * width]);
    rgb_to_grayscale(sub_image_data.get(), sub_gray_image_data.get(), width, filas_proceso);
    // Gather all grayscale sub-images to root process
    MPI_Gather(sub_gray_image_data.get(), delta * width, MPI_UINT8_T,
                gray_image_data, delta * width, MPI_UINT8_T,
                0, MPI_COMM_WORLD);
    if (rank == 0)
    {
        // Save the final grayscale image
        stbi_write_jpg("output_image.jpg", width, height + padding, 1, gray_image_data, 100);
        fmt::println("Grayscale image saved as output_image.jpg");
        // Free image data
        stbi_image_free(image_data);
        delete[] gray_image_data;
    }
    // Finalize MPI
    MPI_Finalize();
    return 0;
}