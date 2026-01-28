cmake_minimum_required(VERSION 3.16)

project(repasoMPII)

find_package(fmt CONFIG REQUIRED)
find_package(Stb REQUIRED)
#find_package(SFML COMPONENTS Network Graphics Window Audio System CONFIG REQUIRED)

#config MPI
set(MPI_ROOT "c:/oneAPI/mpi/latest")
set(MPI_INCLUDE "${MPI_ROOT}/include")
set(MPI_LIB "${MPI_ROOT}/lib")

include_directories(${MPI_INCLUDE})
# tenemos ddentro de esa carpeta extandar , estandar de c
include_directories(${Stb_INCLUDE_DIR})

add_executable(repasoMPII_punto_punto main.cpp escala_grises.cpp)

target_link_libraries(repasoMPII_punto_punto PRIVATE 
    fmt::fmt
    ${MPI_LIB}/impi.lib) # errores en el .h si no encuentra esa configuracion

add_executable(repaso_mpi_colectivo main_colectivo.cpp escala_grises.cpp)

target_link_libraries(repaso_mpi_colectivo PRIVATE 
    fmt::fmt
    ${MPI_LIB}/impi.lib) # errores en el .h si no encuentra esa configuracion

# add_executable(practica_p_p matrices_mult_punto_punto.cpp)

# target_link_libraries(practica_p_p PRIVATE 
#     fmt::fmt
#     ${MPI_LIB}/impi.lib)
