// SPDX-License-Identifier: MIT
// Round-trips a message through the generated code and libprotobuf.
#include <iostream>
#include <string>
#include "hello.pb.h"

int main()
{
	test::Hello in, out;
	in.set_text("hello protobuf");
	in.set_n(42);
	std::string wire;
	if (!in.SerializeToString(&wire) || !out.ParseFromString(wire)
		|| out.text() != "hello protobuf" || out.n() != 42) {
		std::cout << "FAIL: round trip" << std::endl;
		return 1;
	}
	std::cout << "PASS: " << out.text() << " " << out.n() << std::endl;
	return 0;
}
