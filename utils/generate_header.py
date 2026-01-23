import csv

import fire
import jinja2


def main(template_path: str, input_path: str, output_path: str):
    with open(input_path, "r", newline="", encoding="utf-8") as in_fp:
        reader = csv.reader(in_fp)
        headers = next(reader)
        dict_rows = []

        for row in reader:
            grouped = {}
            for i, header in enumerate(headers):
                grouped[header] = row[i].strip() or None
            dict_rows.append(grouped)

    environment = jinja2.Environment()
    template = environment.from_string(open(template_path, "r").read())
    result = template.render(data=dict_rows)

    with open(output_path, "w", encoding="utf-8") as out_fp:
        out_fp.write(result)


if __name__ == "__main__":
    fire.Fire(main)
