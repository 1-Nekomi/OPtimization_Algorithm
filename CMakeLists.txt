cmake_minimum_required(VERSION 4.4.1)

project(OpAl LANGUAGES CXX)

add_executable  (   
                Opt_Alg 
                src/main.cpp
                )

target_include_directories  (
                            Opt_Alg
                            PRIVATE include
                            )   