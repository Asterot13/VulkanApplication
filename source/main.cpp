#include <iostream>
#include <gsl/gsl>

int main(int argc, char* argv[])
{
  gsl::span<gsl::zstring> arguments(argv, argc);
  std::ranges::sort(arguments);

  gsl::not_null<gsl::zstring> arguments_pointer_validated = argv;

  std::cout << "Hello World!" << std::endl;
  return 0;
}