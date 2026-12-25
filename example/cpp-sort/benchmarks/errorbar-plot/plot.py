import argparse
import pathlib
import sys

import numpy
from matplotlib import pyplot


def main():
    parser = argparse.ArgumentParser(description="Plot the results of the errorbar-plot benchmark.")
    parser.add_argument('root', help="directory with the result files to plot")
    parser.add_argument('--alternative-palette',
                        dest='use_alt_palette',
                        action='store_true',
                        help="Use another color palette")
    args = parser.parse_args()

    root = pathlib.Path(args.root)
    result_files = sorted(root.glob('*.csv'))
    if len(result_files) == 0:
        print(f"There are no files to plot in {root}")
        sys.exit(1)

    if args.use_alt_palette:
        palette = pyplot.cm.rainbow(numpy.linspace(0, 1, len(result_files)))
    else:
        palette = ['#377eb8', '#ff7f00', '#4daf4a',
                   '#f781bf', '#a65628', '#984ea3',
                   '#999999', '#e41a1c', '#dede00']
    colors = iter(palette)
    markers = iter(['o', '^', 's', 'p', 'v', '*', 'H', 'X', 'd', 'P', '+'])

    ax = pyplot.gca()

    for result_file in result_files:
        with result_file.open() as fd:
            algo_name = fd.readline().strip()
            data = numpy.genfromtxt(fd, delimiter=',').transpose()
            pow_of_2, size, avg, stddev = data
        ax.errorbar(
            size,
            avg / 1000.0,
            yerr=stddev / 1000.0, 
            label=algo_name,
            color=next(colors),
            marker=next(markers)
        )

    ax.grid(True)
    ax.set_xlabel('Size')
    ax.set_ylabel('Time [s] (lower is better)')
    ax.set_xscale('log', base=2)
    ax.set_yscale('log')

    pyplot.title("Sorting std::vector<int>")
    pyplot.legend(loc='best')

    figure = pyplot.gcf()
    figure.set_size_inches(10, 6)

    pyplot.show()


if __name__ == '__main__':
    main()
