#!/bin/bash

# Build script for Modo Tech Integration Proposal PDF
# Requires: asciidoctor-pdf

echo "Building Modo Tech Integration Proposal PDF..."

# Check if asciidoctor-pdf is installed
if ! command -v asciidoctor-pdf &> /dev/null; then
    echo "Error: asciidoctor-pdf is not installed."
    echo "Install with: gem install asciidoctor-pdf"
    exit 1
fi

# Generate PDF
asciidoctor-pdf \
    -a pdf-page-size=A4 \
    -a pdf-page-margin=1in \
    -a icons=font \
    -a source-highlighter=rouge \
    -a toc=left \
    -a toclevels=3 \
    -a sectnums \
    tech_integration_proposal.adoc

if [ $? -eq 0 ]; then
    echo "✅ PDF generated successfully: tech_integration_proposal.pdf"
    echo "📄 File size: $(du -h tech_integration_proposal.pdf | cut -f1)"
else
    echo "❌ Error generating PDF"
    exit 1
fi 