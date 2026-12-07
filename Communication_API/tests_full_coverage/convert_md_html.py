import markdown

# Read markdown file
with open('TEST_DESCRIPTION.md', 'r', encoding='utf-8') as f:
    md_content = f.read()

# Convert to HTML
html_content = markdown.markdown(md_content, extensions=['extra', 'codehilite'])

# Create full HTML page
full_html = f"""
<!DOCTYPE html>
<html>
<head>
    <meta charset="UTF-8">
    <title>Converted Document</title>
</head>
<body>
    {html_content}
</body>
</html>
"""

# Save to file
with open('TEST_DESCRIPTION.html', 'w', encoding='utf-8') as f:
    f.write(full_html)