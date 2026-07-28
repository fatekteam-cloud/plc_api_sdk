// custom.js - Robust index page detection and sidebar hiding

document.addEventListener('DOMContentLoaded', function() {
    // Method 1: Check URL
    const isIndexFromURL = window.location.pathname.endsWith('/') || 
                          window.location.pathname.endsWith('index.html');
    
    // Method 2: Check for landing-container (our custom element)
    const hasLandingContainer = document.querySelector('.landing-container') !== null;
    
    // Method 3: Check document title
    const isIndexFromTitle = document.title.includes('M-PLC SDK Documentation - V1.0.8') &&
                            !document.title.includes('User Manual') &&
                            !document.title.includes('API') &&
                            !document.title.includes('Client') &&
                            !document.title.includes('Wrapper') &&
                            !document.title.includes('Python') &&
                            !document.title.includes('C#');
    
    // If any method confirms this is index, add class
    if (isIndexFromURL || hasLandingContainer || isIndexFromTitle) {
        document.body.classList.add('index-page');
        console.log('✓ Index page detected and class added');
        
        // Force immediate hiding of sidebar
        const sidebar = document.querySelector('.sidebar-drawer');
        if (sidebar) {
            sidebar.style.display = 'none';
            sidebar.style.width = '0';
            sidebar.style.maxWidth = '0';
            sidebar.style.flex = '0 0 0';
        }
        
        // Force main to take full width
        const main = document.querySelector('main');
        if (main) {
            main.style.width = '100%';
            main.style.maxWidth = '100%';
            main.style.marginLeft = '0';
        }
    }
});