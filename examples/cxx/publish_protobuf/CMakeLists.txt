# Copyright (c) 2024 Contributors to the Eclipse Foundation
#
# See the NOTICE file(s) distributed with this work for additional
# information regarding copyright ownership.
#
# This program and the accompanying materials are made available under the
# terms of the Apache Software License 2.0 which is available at
# https://www.apache.org/licenses/LICENSE-2.0, or the MIT license
# which is available at https://opensource.org/licenses/MIT.
#
# SPDX-License-Identifier: Apache-2.0 OR MIT

cmake_minimum_required(VERSION 3.22)
project(example_cxx_publish_protobuf LANGUAGES CXX)

find_package(iceoryx2-cxx 0.6.1 REQUIRED)
find_package(Protobuf REQUIRED)

add_executable(example_cxx_publish_protobuf src/publisher.cpp src/message.pb.cc)
target_link_libraries(example_cxx_publish_protobuf iceoryx2-cxx::static-lib-cxx ${Protobuf_LIBRARIES})

add_executable(example_cxx_subscribe_protobuf src/subscriber.cpp src/message.pb.cc)
target_link_libraries(example_cxx_subscribe_protobuf iceoryx2-cxx::static-lib-cxx ${Protobuf_LIBRARIES})
