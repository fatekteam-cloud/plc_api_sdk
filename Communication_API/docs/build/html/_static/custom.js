// custom.js - Detect index page and add class

document.addEventListener('DOMContentLoaded', function() {
    // Multiple detection methods
    const url = window.location.pathname;
    const isIndex = url.endsWith('/') || 
                   url.endsWith('/index.html') ||
                   url.includes('index.html');
    
    const hasLandingContainer = document.querySelector('.landing-container') !== null;
    
    if (isIndex || hasLandingContainer) {
        document.body.classList.add('index-page');
        
        // Force inline styles for aggressive hiding
        const sidebar = document.querySelector('.sidebar-drawer');
        if (sidebar) {
            sidebar.style.cssText = 'display: none !important; visibility: hidden !important; width: 0 !important; flex: 0 0 0 !important;';
        }
        
        const toc = document.querySelector('.toc-drawer');
        if (toc) {
            toc.style.cssText = 'display: none !important; visibility: hidden !important;';
        }
        
        const main = document.querySelector('.main');
        if (main) {
            main.style.cssText = 'width: 100% !important; max-width: 100% !important; flex: 1 1 100% !important;';
        }
        
        console.log('✓ Index page detected - sidebar hidden, main expanded');
    }
});